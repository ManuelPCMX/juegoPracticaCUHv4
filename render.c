#include "render.h"
#include "consola.h"
#include <stdio.h>
#define nombre_juego "Laberinto del CUH"

void render_menu(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== %s ===\n", nombre_juego);
    printf("=== MENU PRINCIPAL ===\n");
    printf("1. Jugar\n");
    printf("2. Ver instrucciones\n");
    printf("3. Salir\n");
    printf("\nEstado: %s\n", j->mensaje);
    printf("Seleccione una opcion: ");
}

void render_pausa(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== JUEGO PAUSADO ===\n");
    printf("P. Continuar\n");
    printf("M. Volver al menu principal\n");
    printf("\nEstado: %s\n", j->mensaje);
    printf("Seleccione una opcion: ");
}

void render_confirmar_menu(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== CONFIRMAR SALIDA AL MENU ===\n");
    printf("Se perdera el avance actual de la partida.\n");
    printf("S. Confirmar y volver al menu\n");
    printf("N. Cancelar y seguir en pausa\n");
    printf("\nEstado: %s\n", j->mensaje);
    printf("Seleccione una opcion: ");
}

void render_instrucciones(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== INSTRUCCIONES ===\n");
    printf("Objetivo : captura 20 trofeos ($) en el laberinto para ganar.\n");
    printf("Jugador  : @   Enemigos: X (hasta %d simultaneos)\n", MAX_ENEMIGOS);
    printf("Movimiento: W arriba, A izquierda, S abajo, D derecha.\n");
    printf("P: pausar partida.   Q: salir del juego.\n");
    printf("\nReglas especiales:\n");
    printf("  - Tienes %d vidas. Al chocar con un enemigo pierdes 1 vida y 1 trofeo.\n", VIDAS_INICIALES);
    printf("  - Si pierdes todas las vidas, es derrota.\n");
    printf("  - Al ser atrapado regresas a la posicion inicial.\n");
    printf("  - Cada %d trofeos capturados ganas 1 vida extra.\n", TROFEOS_POR_VIDA);
    printf("  - Los enemigos se mueven solos aunque no te muevas.\n");
    printf("\nPresiona B para volver al menu principal.\n");
    printf("\nEstado: %s\n", j->mensaje);
}

void render_juego(const Juego *j)
{
    consola_limpiar_simple();

    // --- HUD ---
    printf("Pasos: %d | Tecla: %c | Choques: %d\n",
           j->pasos, j->ultima_tecla, j->choques);
    printf("Vidas: %d | Trofeos: %d/%d | Proximo bonus vida en: %d trofeo(s)\n",
           j->vidas,
           j->trofeos_capturados,
           TROFEOS_PARA_GANAR,
           TROFEOS_POR_VIDA - j->trofeos_proximo_vida);
    printf("Estado: %s\n\n", j->mensaje);

    // --- Mapa ---
    for (int y = 0; y < ALTO; y++)
    {
        for (int x = 0; x < ANCHO; x++)
        {
            // Jugador
            if (x == j->jugador_x && y == j->jugador_y)
            {
                putchar('@');
                continue;
            }

            // Cualquier enemigo activo
            int es_enemigo = 0;
            for (int i = 0; i < MAX_ENEMIGOS; i++)
            {
                if (j->enemigos[i].activo &&
                    j->enemigos[i].x == x && j->enemigos[i].y == y)
                {
                    putchar('X');
                    es_enemigo = 1;
                    break;
                }
            }
            if (es_enemigo) continue;

            // Trofeo
            if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
            {
                putchar('$');
                continue;
            }

            // Mapa base
            putchar(j->mapa[y][x]);
        }
        putchar('\n');
    }

    puts("\nControles: W/A/S/D mover, P pausa, Q salir");
}

void render_victoria(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== VICTORIA! ===\n");
    printf("Capturaste %d trofeos en %d pasos con %d choques. Vidas restantes: %d\n",
           j->trofeos_capturados, j->pasos, j->choques, j->vidas);
    printf("R. Reiniciar   M. Menu principal   Q. Salir\n");
    printf("\nEstado: %s\n", j->mensaje);
}

void render_derrota(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== DERROTA ===\n");
    printf("Te quedaste sin vidas tras %d pasos y %d choques. Trofeos alcanzados: %d/%d\n",
           j->pasos, j->choques, j->trofeos_capturados, TROFEOS_PARA_GANAR);
    printf("R. Reiniciar   M. Menu principal   Q. Salir\n");
    printf("\nEstado: %s\n", j->mensaje);
}