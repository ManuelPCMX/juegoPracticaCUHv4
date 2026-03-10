#include "juego.h"
#include "render.h"
#include "entrada.h"
#include "consola.h"
#include <string.h>
#include <conio.h>   // _kbhit, _getch
#include <windows.h> // Sleep

// ---------------------------------------------------------------------------
// Registro de tecla (solo imprimibles)
// ---------------------------------------------------------------------------
static void registrar_tecla(Juego *j, char tecla)
{
    if (tecla >= 32 && tecla <= 126)
        j->ultima_tecla = tecla;
    else
        j->ultima_tecla = '?';
}

// ---------------------------------------------------------------------------
// Convierte tecla WASD en vector de desplazamiento
// ---------------------------------------------------------------------------
static int tecla_a_vector(char tecla, int *dx, int *dy)
{
    *dx = 0; *dy = 0;
    if      (tecla == 'w' || tecla == 'W') { *dy = -1; return 1; }
    else if (tecla == 's' || tecla == 'S') { *dy =  1; return 1; }
    else if (tecla == 'a' || tecla == 'A') { *dx = -1; return 1; }
    else if (tecla == 'd' || tecla == 'D') { *dx =  1; return 1; }
    return 0;
}

// ---------------------------------------------------------------------------
// Manejadores de cada estado
// ---------------------------------------------------------------------------
static void manejar_menu(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);
    if (tecla == '1')
    {
        juego_reiniciar_partida(j);
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == '2')
    {
        j->estado = ESTADO_INSTRUCCIONES;
        strcpy(j->mensaje, "Consulta los controles antes de jugar.");
    }
    else if (tecla == '3')
    {
        strcpy(j->mensaje, "Saliendo del juego.");
        j->estado = ESTADO_SALIR;
    }
    else
        strcpy(j->mensaje, "Comando no valido.");
}

static void manejar_pausa(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);
    if (tecla == 'p' || tecla == 'P')
    {
        strcpy(j->mensaje, "Partida reanudada.");
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == 'm' || tecla == 'M')
    {
        strcpy(j->mensaje, "Confirma si deseas volver al menu principal.");
        j->estado = ESTADO_CONFIRMAR_MENU;
    }
    else
        strcpy(j->mensaje, "Comando no valido.");
}

static void manejar_confirmar_menu(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);
    if (tecla == 's' || tecla == 'S')
    {
        j->partida_activa = 0;
        strcpy(j->mensaje, "Regresaste al menu principal.");
        j->estado = ESTADO_MENU;
    }
    else if (tecla == 'n' || tecla == 'N')
    {
        strcpy(j->mensaje, "Se conservo el avance actual.");
        j->estado = ESTADO_PAUSA;
    }
    else
        strcpy(j->mensaje, "Comando no valido.");
}

static void manejar_instrucciones(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);
    if (tecla == 'b' || tecla == 'B')
    {
        strcpy(j->mensaje, "Volviste al menu principal.");
        j->estado = ESTADO_MENU;
    }
    else
        strcpy(j->mensaje, "Comando no valido. Presiona B para volver.");
}

static void manejar_jugando(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == 'p' || tecla == 'P')
    {
        strcpy(j->mensaje, "Partida pausada.");
        j->estado = ESTADO_PAUSA;
        return;
    }
    if (tecla == 'q' || tecla == 'Q')
    {
        strcpy(j->mensaje, "Saliendo del juego.");
        j->estado = ESTADO_SALIR;
        return;
    }

    int dx, dy;
    if (tecla_a_vector(tecla, &dx, &dy))
        juego_intentar_mover(j, dx, dy);
    else
        strcpy(j->mensaje, "Usa WASD para moverte, P pausar, Q salir.");
}

static void manejar_victoria(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);
    if (tecla == 'r' || tecla == 'R')
    {
        juego_reiniciar_partida(j);
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == 'm' || tecla == 'M')
    {
        j->partida_activa = 0;
        j->estado = ESTADO_MENU;
        strcpy(j->mensaje, "Regresaste al menu principal.");
    }
    else if (tecla == 'q' || tecla == 'Q')
    {
        j->estado = ESTADO_SALIR;
    }
    else
        strcpy(j->mensaje, "Presiona R reiniciar, M menu o Q salir.");
}

static void manejar_derrota(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);
    if (tecla == 'r' || tecla == 'R')
    {
        juego_reiniciar_partida(j);
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == 'm' || tecla == 'M')
    {
        j->partida_activa = 0;
        j->estado = ESTADO_MENU;
        strcpy(j->mensaje, "Regresaste al menu principal.");
    }
    else if (tecla == 'q' || tecla == 'Q')
    {
        j->estado = ESTADO_SALIR;
    }
    else
        strcpy(j->mensaje, "Presiona R reiniciar, M menu o Q salir.");
}

// ---------------------------------------------------------------------------
// Main: bucle con movimiento automatico de enemigos
// Logica:
//   - Cada INTERVALO_MS milisegundos se llama juego_tick().
//   - Si el jugador presiona una tecla ANTES de ese intervalo, se procesa
//     inmediatamente y se reinicia el contador del tick.
// ---------------------------------------------------------------------------
#define INTERVALO_MS 300   // ms entre ticks automaticos de enemigos

int main(void)
{
    Juego juego;
    juego_inicializar(&juego);

    DWORD ultimo_tick = GetTickCount();

    while (juego.estado != ESTADO_SALIR)
    {
        // --- Render del frame actual ---
        switch (juego.estado)
        {
        case ESTADO_MENU:           render_menu(&juego);           break;
        case ESTADO_JUGANDO:        render_juego(&juego);          break;
        case ESTADO_PAUSA:          render_pausa(&juego);          break;
        case ESTADO_CONFIRMAR_MENU: render_confirmar_menu(&juego); break;
        case ESTADO_INSTRUCCIONES:  render_instrucciones(&juego);  break;
        case ESTADO_VICTORIA:       render_victoria(&juego);       break;
        case ESTADO_DERROTA:        render_derrota(&juego);        break;
        default: break;
        }

        // --- Esperar entrada con timeout para movimiento automatico ---
        if (juego.estado == ESTADO_JUGANDO)
        {
            // Bucle de espera no bloqueante
            char tecla = 0;
            int tecla_recibida = 0;

            while (!tecla_recibida)
            {
                DWORD ahora = GetTickCount();
                DWORD transcurrido = ahora - ultimo_tick;

                if (transcurrido >= INTERVALO_MS)
                {
                    // Tiempo agotado: mover enemigos automaticamente
                    ultimo_tick = ahora;
                    juego_mover_enemigos(&juego);

                    // Si el movimiento automatico termino la partida, salir del bucle interno
                    if (juego.estado != ESTADO_JUGANDO)
                    {
                        tecla_recibida = 1;
                        break;
                    }

                    // Redibujar tras el movimiento automatico
                    render_juego(&juego);
                }

                if (_kbhit())
                {
                    int raw = _getch();
                    if (raw == 0 || raw == 224)
                    {
                        _getch(); // Descartar segunda parte de teclas especiales
                        tecla = '\0';
                    }
                    else
                    {
                        tecla = (char)raw;
                    }
                    ultimo_tick = GetTickCount(); // Reiniciar contador tras tecla
                    tecla_recibida = 1;
                }
                else
                {
                    Sleep(20); // Ceder CPU brevemente
                }
            }

            if (tecla != 0 && juego.estado == ESTADO_JUGANDO)
                manejar_jugando(&juego, tecla);
        }
        else
        {
            // Fuera del juego: lectura bloqueante normal
            char tecla = entrada_leer_tecla();
            switch (juego.estado)
            {
            case ESTADO_MENU:           manejar_menu(&juego, tecla);           break;
            case ESTADO_PAUSA:          manejar_pausa(&juego, tecla);          break;
            case ESTADO_CONFIRMAR_MENU: manejar_confirmar_menu(&juego, tecla); break;
            case ESTADO_INSTRUCCIONES:  manejar_instrucciones(&juego, tecla);  break;
            case ESTADO_VICTORIA:       manejar_victoria(&juego, tecla);       break;
            case ESTADO_DERROTA:        manejar_derrota(&juego, tecla);        break;
            default: break;
            }
        }
    }

    return 0;
}