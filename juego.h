#ifndef JUEGO_H
#define JUEGO_H

// Dimensiones fijas del mapa
#define ALTO 10
#define ANCHO 20

// Reglas de juego
#define TROFEOS_PARA_GANAR    20
#define VIDAS_INICIALES        3
#define TROFEOS_POR_VIDA       5   // Cada 5 trofeos acumulados se otorga una vida extra
#define MAX_ENEMIGOS           4   // Cantidad máxima de enemigos simultáneos

// Intervalo de movimiento automático del enemigo (en "ticks" del bucle principal)
#define TICKS_MOVIMIENTO_ENEMIGO 8

// Enumeración de estados del programa
typedef enum {
    ESTADO_MENU,
    ESTADO_JUGANDO,
    ESTADO_PAUSA,
    ESTADO_CONFIRMAR_MENU,
    ESTADO_INSTRUCCIONES,
    ESTADO_SALIR,
    ESTADO_VICTORIA,
    ESTADO_DERROTA
} EstadoJuego;

// Estructura para un enemigo individual
typedef struct {
    int x;
    int y;
    int activo;
} Enemigo;

// Estructura principal del juego
typedef struct {
    char mapa[ALTO][ANCHO + 1]; // +1 para el carácter nulo
    int jugador_x;
    int jugador_y;
    int jugador_inicio_x;       // Posición inicial para reaparecer tras colisión
    int jugador_inicio_y;
    int pasos;
    int choques;
    int vidas;
    int partida_activa;
    char ultima_tecla;
    char mensaje[128];
    int meta_x;
    int meta_y;
    int trofeo_activo;
    int trofeos_capturados;
    int trofeos_proximo_vida;   // Contador parcial para la siguiente vida extra
    Enemigo enemigos[MAX_ENEMIGOS];
    int num_enemigos;           // Cuántos enemigos hay actualmente activos
    int tick;                   // Contador de ciclos para movimiento automático
    EstadoJuego estado;
} Juego;

// Inicialización
void juego_inicializar(Juego *j);
void juego_reiniciar_partida(Juego *j);

// Movimiento del jugador
void juego_intentar_mover(Juego *j, int dx, int dy);

// Consultas de mapa
int juego_es_pared(const Juego *j, int x, int y);
int juego_posicion_ocupada(const Juego *j, int x, int y);

// Trofeos
void juego_agregar_trofeo(Juego *j, int x, int y);
void juego_agregar_trofeo_aleatorio(Juego *j);

// Enemigos
int  juego_agregar_enemigo_aleatorio(Juego *j);
void juego_mover_enemigos(Juego *j);  // Mueve TODOS los enemigos
void juego_tick(Juego *j);            // Llamar cada ciclo; mueve enemigos automáticamente

#endif // JUEGO_H