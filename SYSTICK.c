/*************************************************************************************************
 * Archivo:       SYSTICK.c
 * Descripción:   Implementación de funciones de retardo por software controladas mediante
 * el temporizador de hardware del núcleo (SysTick).
 *************************************************************************************************/
#include "SYSTICK.h" // Incluye los prototipos de las funciones de retardo

// --- REGISTROS DEL TEMPORIZADOR SYSTICK ---
#define NVIC_ST_CTRL_R      (*((volatile uint32_t *)0xE000E010)) // Registro de control y estado del temporizador SysTick
#define NVIC_ST_RELOAD_R    (*((volatile uint32_t *)0xE000E014)) // Registro que almacena el valor de recarga (conteo inicial)
#define NVIC_ST_CURRENT_R   (*((volatile uint32_t *)0xE000E018)) // Registro que contiene el valor actual del contador descendente

void SysTick_Wait10ms(void) {
    NVIC_ST_CTRL_R = 0;             // Desactiva el SysTick temporalmente para configurar de forma segura sus registros
    NVIC_ST_RELOAD_R = 39999;       // Establece el valor límite superior; a 4MHz, 40,000 ciclos equivalen a 10 milisegundos (40000 - 1)
    NVIC_ST_CURRENT_R = 0;          // Escribir cualquier valor en este registro limpia el contador y resetea la bandera de conteo (COUNTFLAG)
    NVIC_ST_CTRL_R = 0x00000001;    // Habilita el temporizador sin interrupciones, utilizando el oscilador PIOSC (Bit 0 en 1, Bit 2 en 0)
    while((NVIC_ST_CTRL_R & 0x00010000) == 0){}; // Bucle de espera bloqueante verificando si la bandera COUNTFLAG (Bit 16) se ha activado
    NVIC_ST_CTRL_R = 0;             // Apaga nuevamente el temporizador SysTick una vez finalizado el retardo
}

void Delay_ms(uint32_t tiempo_ms) {
    uint32_t x, y;                               // Variables contadoras para los bucles anidados
    for(x = 0; x < tiempo_ms; x++) {             // Bucle exterior que se repetirá tantas veces como milisegundos se hayan solicitado
        for(y = 0; y < 1333; y++) {}             // Bucle interior vacío calibrado empíricamente; ~1333 iteraciones equivalen a 1ms
    }
}
