#include "juego.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

// ---------------------------------------------------------------------------
// Mapa base fijo
// ---------------------------------------------------------------------------
static const char *MAPA_FIJO[ALTO] = {
    "###################",
    "# ### #  ### ## ###",
    "#                 #",
    "#     #   # # # # #",
    "#   # ##### #   # #",
    "#       #     ### #",
    "#   ### # ###   # #",
    "#                 #",
    "#   ##### #####   #",
    "###################"};

// ---------------------------------------------------------------------------
// Consultas basicas
// ---------------------------------------------------------------------------
int juego_es_pared(const Juego *j, int x, int y)
{
    if (x < 0 || x >= ANCHO || y < 0 || y >= ALTO)
        return 1;
    return (j->mapa[y][x] == '#');
}

int juego_posicion_ocupada(const Juego *j, int x, int y)
{
    if (x == j->jugador_x && y == j->jugador_y)
        return 1;
    if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
        return 1;
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (j->enemigos[i].activo && x == j->enemigos[i].x && y == j->enemigos[i].y)
            return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Trofeos
// ---------------------------------------------------------------------------
void juego_agregar_trofeo(Juego *j, int x, int y)
{
    if (juego_es_pared(j, x, y) || (x == j->jugador_x && y == j->jugador_y))
    {
        j->trofeo_activo = 0;
        strcpy(j->mensaje, "No se pudo colocar el trofeo, posicion invalida.");
        return;
    }
    j->meta_x = x;
    j->meta_y = y;
    j->trofeo_activo = 1;
    strcpy(j->mensaje, "Trofeo colocado en el mapa.");
}

void juego_agregar_trofeo_aleatorio(Juego *j)
{
    int x, y;
    int intentos = 0;
    const int max_intentos = 100;

    do
    {
        x = rand() % (ANCHO - 2) + 1;
        y = rand() % (ALTO - 2) + 1;
        intentos++;
    } while (intentos < max_intentos &&
             (juego_es_pared(j, x, y) || juego_posicion_ocupada(j, x, y)));

    if (intentos >= max_intentos)
    {
        j->trofeo_activo = 0;
        strcpy(j->mensaje, "No se pudo colocar el trofeo.");
        return;
    }

    j->meta_x = x;
    j->meta_y = y;
    j->trofeo_activo = 1;
}

// ---------------------------------------------------------------------------
// Enemigos
// ---------------------------------------------------------------------------
int juego_agregar_enemigo_aleatorio(Juego *j)
{
    // Buscar slot libre
    int slot = -1;
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (!j->enemigos[i].activo)
        {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return 0; // Ya hay MAX_ENEMIGOS activos

    int x, y;
    int intentos = 0;
    const int max_intentos = 200;

    do
    {
        x = rand() % (ANCHO - 2) + 1;
        y = rand() % (ALTO - 2) + 1;
        intentos++;
    } while (intentos < max_intentos &&
             (juego_es_pared(j, x, y) || juego_posicion_ocupada(j, x, y)));

    if (intentos >= max_intentos)
    {
        strcpy(j->mensaje, "No se pudo colocar al enemigo.");
        return 0;
    }

    j->enemigos[slot].x = x;
    j->enemigos[slot].y = y;
    j->enemigos[slot].activo = 1;
    j->num_enemigos++;
    return 1;
}

// Gestiona colision de UN enemigo contra el jugador.
// Devuelve 1 si hubo colision, 0 si no.
static int resolver_colision_enemigo(Juego *j, int idx)
{
    Enemigo *e = &j->enemigos[idx];
    if (!e->activo)
        return 0;
    if (e->x != j->jugador_x || e->y != j->jugador_y)
        return 0;

    // Hay colision
    j->vidas--;

    // Descontar un trofeo capturado (minimo 0)
    if (j->trofeos_capturados > 0)
        j->trofeos_capturados--;

    // Ajustar el contador parcial hacia la proxima vida
    if (j->trofeos_proximo_vida > 0)
        j->trofeos_proximo_vida--;

    if (j->vidas <= 0)
    {
        j->vidas = 0;
        j->estado = ESTADO_DERROTA;
        j->partida_activa = 0;
        strcpy(j->mensaje, "Sin vidas. Fin del juego.");
    }
    else
    {
        // Regresar jugador a posicion inicial
        j->jugador_x = j->jugador_inicio_x;
        j->jugador_y = j->jugador_inicio_y;
        snprintf(j->mensaje, sizeof(j->mensaje),
                 "Te atraparon! Vidas restantes: %d | Trofeos: %d",
                 j->vidas, j->trofeos_capturados);
    }
    return 1;
}

void juego_mover_enemigos(Juego *j)
{
    if (j->estado != ESTADO_JUGANDO)
        return;

    int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (!j->enemigos[i].activo)
            continue;

        int movido = 0;
        int intentos = 0;
        while (!movido && intentos < 10)
        {
            int d = rand() % 4;
            int nx = j->enemigos[i].x + dirs[d][0];
            int ny = j->enemigos[i].y + dirs[d][1];

            if (juego_es_pared(j, nx, ny)) { intentos++; continue; }
            if (j->trofeo_activo && nx == j->meta_x && ny == j->meta_y) { intentos++; continue; }

            // No solaparse con otro enemigo
            int choca = 0;
            for (int k = 0; k < MAX_ENEMIGOS; k++)
            {
                if (k != i && j->enemigos[k].activo &&
                    j->enemigos[k].x == nx && j->enemigos[k].y == ny)
                { choca = 1; break; }
            }
            if (choca) { intentos++; continue; }

            j->enemigos[i].x = nx;
            j->enemigos[i].y = ny;
            movido = 1;
        }

        // Revisar colision con el jugador tras mover
        if (resolver_colision_enemigo(j, i))
        {
            if (j->estado == ESTADO_DERROTA)
                return;
        }
    }
}

// Tick automatico: se llama cada ciclo del bucle principal
void juego_tick(Juego *j)
{
    if (j->estado != ESTADO_JUGANDO)
        return;

    j->tick++;
    if (j->tick >= TICKS_MOVIMIENTO_ENEMIGO)
    {
        j->tick = 0;
        juego_mover_enemigos(j);
    }
}

// ---------------------------------------------------------------------------
// Movimiento del jugador
// ---------------------------------------------------------------------------
void juego_intentar_mover(Juego *j, int dx, int dy)
{
    int nx = j->jugador_x + dx;
    int ny = j->jugador_y + dy;

    if (juego_es_pared(j, nx, ny))
    {
        j->choques++;
        strcpy(j->mensaje, "Has chocado contra una pared.");
        return;
    }

    j->jugador_x = nx;
    j->jugador_y = ny;
    j->pasos++;

    // Revisar colision con cualquier enemigo
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (resolver_colision_enemigo(j, i))
        {
            if (j->estado == ESTADO_DERROTA)
                return;
            return; // Fue colision con vida restante, jugador regresado
        }
    }

    // Revisar si capturo el trofeo
    if (j->trofeo_activo && j->jugador_x == j->meta_x && j->jugador_y == j->meta_y)
    {
        j->trofeos_capturados++;
        j->trofeos_proximo_vida++;

        if (j->trofeos_proximo_vida >= TROFEOS_POR_VIDA)
        {
            j->trofeos_proximo_vida = 0;
            j->vidas++;
            snprintf(j->mensaje, sizeof(j->mensaje),
                     "Trofeo capturado. +1 vida! Vidas: %d | Total: %d/%d",
                     j->vidas, j->trofeos_capturados, TROFEOS_PARA_GANAR);
        }
        else
        {
            snprintf(j->mensaje, sizeof(j->mensaje),
                     "Trofeo! %d/%d. Bonus vida en %d trofeo(s) mas.",
                     j->trofeos_capturados, TROFEOS_PARA_GANAR,
                     TROFEOS_POR_VIDA - j->trofeos_proximo_vida);
        }

        if (j->trofeos_capturados >= TROFEOS_PARA_GANAR)
        {
            j->trofeo_activo = 0;
            j->estado = ESTADO_VICTORIA;
            j->partida_activa = 0;
            strcpy(j->mensaje, "GANASTE! Capturaste 20 trofeos.");
        }
        else
        {
            juego_agregar_trofeo_aleatorio(j);
        }
    }
    else
    {
        strcpy(j->mensaje, "Movimiento realizado.");
    }

    // Mover enemigos al moverse el jugador
    if (j->estado == ESTADO_JUGANDO)
        juego_mover_enemigos(j);
}

// ---------------------------------------------------------------------------
// Inicializacion y reinicio
// ---------------------------------------------------------------------------
void juego_reiniciar_partida(Juego *j)
{
    for (int y = 0; y < ALTO; y++)
    {
        strncpy(j->mapa[y], MAPA_FIJO[y], ANCHO);
        j->mapa[y][ANCHO] = '\0';
    }

    j->jugador_x = 1;
    j->jugador_y = 1;

    if (juego_es_pared(j, j->jugador_x, j->jugador_y))
    {
        for (int y = 1; y < ALTO - 1; y++)
            for (int x = 1; x < ANCHO - 1; x++)
                if (!juego_es_pared(j, x, y))
                {
                    j->jugador_x = x;
                    j->jugador_y = y;
                    goto posicion_encontrada;
                }
    }
posicion_encontrada:

    j->jugador_inicio_x     = j->jugador_x;
    j->jugador_inicio_y     = j->jugador_y;
    j->pasos                = 0;
    j->choques              = 0;
    j->vidas                = VIDAS_INICIALES;
    j->partida_activa       = 1;
    j->ultima_tecla         = '-';
    j->trofeos_capturados   = 0;
    j->trofeos_proximo_vida = 0;
    j->tick                 = 0;
    j->num_enemigos         = 0;

    for (int i = 0; i < MAX_ENEMIGOS; i++)
        j->enemigos[i].activo = 0;

    strcpy(j->mensaje, "Partida iniciada. Captura 20 trofeos para ganar.");

    juego_agregar_trofeo_aleatorio(j);
    juego_agregar_enemigo_aleatorio(j);
    juego_agregar_enemigo_aleatorio(j);
}

void juego_inicializar(Juego *j)
{
    srand((unsigned int)time(NULL));
    juego_reiniciar_partida(j);
    j->estado = ESTADO_MENU;
    j->partida_activa = 0;
    strcpy(j->mensaje, "Bienvenido al laberinto.");
}