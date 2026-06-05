/*************************************************************************************************
 * Archivo:       SYSTICK.h
 * Descripción:   Prototipos de funciones para la configuración y control del temporizador
 * del sistema (SysTick), orientado a la generación de retardos precisos.
 *************************************************************************************************/
#ifndef SYSTICK_H // Verifica si el macro SYSTICK_H aún no se ha definido en la fase de compilación
#define SYSTICK_H // Define el macro para evitar la duplicación de este bloque de código

#include <stdint.h> // Integra el soporte de definiciones numéricas estandarizadas

// --- Prototipos de funciones para retardos de tiempo controlados por hardware ---
void SysTick_Wait10ms(void);       // Recarga el valor del SysTick para generar un conteo decreciente exacto de 10 milisegundos
void Delay_ms(uint32_t tiempo_ms); // Ejecuta un bucle basado en llamadas a SysTick para lograr retardos genéricos en milisegundos

#endif /* SYSTICK_H */ // Concluye la estructura condicional de la guardia de inclusión
