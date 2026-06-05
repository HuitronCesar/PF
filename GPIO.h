/*************************************************************************************************
 * Archivo:       GPIO.h
 * Descripción:   Definición de registros de hardware y prototipos de funciones para la
 * configuración y control de los puertos de propósito general (GPIO).
 *************************************************************************************************/
#ifndef GPIO_H // Directiva de preprocesador para evitar la inclusión múltiple de este archivo
#define GPIO_H // Define el macro GPIO_H para marcar el archivo como ya procesado

#include <stdint.h> // Importa definiciones de tipos de datos enteros de ancho exacto

// --- Definición de registros de datos GPIO expuestos para su uso directo en main.c ---
// Puntero volátil al registro de datos del Puerto F, base 0x4005D000, offset en 0x3FC para pines 0-7
#define GPIO_PORTF_DATA_R   (*((volatile uint32_t *)0x4005D3FC))
// Puntero volátil al registro de datos del Puerto N, base 0x40064000, offset en 0x3FC para pines 0-7
#define GPIO_PORTN_DATA_R   (*((volatile uint32_t *)0x400643FC))

// --- Prototipos de funciones para configuración de los GPIO ---
void Configurar_Puertos(void);        // Habilita el reloj del sistema para los puertos y configura entradas/salidas
void Configurar_Interrupciones(void); // Configura, asigna prioridad y habilita las interrupciones externas de los pines

#endif /* GPIO_H */ // Fin de la guardia de inclusión del archivo de cabecera
