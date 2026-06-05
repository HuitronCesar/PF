/*************************************************************************************************
 * Archivo:       ADC.c
 * Descripción:   Implementación del convertidor analógico-digital (ADC0) para lectura
 * de los ejes X e Y de un Joystick, incluyendo inicialización obligatoria de reloj (PLL).
 *************************************************************************************************/
#include "ADC.h" // Importa los prototipos de las funciones expuestas de ADC

// --- RELOJES Y CONTROL DEL SISTEMA ---
#define SYSCTL_RCGCADC_R    (*((volatile uint32_t *)0x400FE638)) // Registro para habilitar el reloj del módulo ADC
#define SYSCTL_RCGCGPIO_R   (*((volatile uint32_t *)0x400FE608)) // Registro para habilitar el reloj de los puertos GPIO
#define SYSCTL_PRADC_R      (*((volatile uint32_t *)0x400FEA38)) // Registro de confirmación de reloj listo para ADC
#define SYSCTL_PRGPIO_R     (*((volatile uint32_t *)0x400FEA08)) // Registro de confirmación de reloj listo para GPIO
#define SYSCTL_SRADC_R      (*((volatile uint32_t *)0x400FE538)) // Registro de reinicio (Software Reset) del módulo ADC

// --- REGISTROS DEL PLL (Control de Frecuencia) ---
#define SYSCTL_PLLFREQ0_R   (*((volatile uint32_t *)0x400FE160)) // Registro de control de frecuencia base 0 del PLL
#define SYSCTL_PLLSTAT_R    (*((volatile uint32_t *)0x400FE168)) // Registro de estado del PLL (Lock)

// --- REGISTROS PUERTO E (Base: 0x4005C000) ---
#define GPIO_PORTE_DIR_R    (*((volatile uint32_t *)0x4005C400)) // Registro de dirección (Entrada/Salida)
#define GPIO_PORTE_AFSEL_R  (*((volatile uint32_t *)0x4005C420)) // Registro de selección de función alterna
#define GPIO_PORTE_PUR_R    (*((volatile uint32_t *)0x4005C510)) // Registro de habilitación de resistencias Pull-Up
#define GPIO_PORTE_DEN_R    (*((volatile uint32_t *)0x4005C51C)) // Registro de habilitación de función digital
#define GPIO_PORTE_AMSEL_R  (*((volatile uint32_t *)0x4005C528)) // Registro de selección de modo analógico
#define GPIO_PORTE_DATA_R   (*((volatile uint32_t *)0x4005C3FC)) // Registro de datos de lectura/escritura

// --- REGISTROS ADC0 (Base: 0x40038000) ---
#define ADC0_ACTSS_R        (*((volatile uint32_t *)0x40038000)) // Registro de activación de muestreo (Habilita secuenciadores)
#define ADC0_RIS_R          (*((volatile uint32_t *)0x40038004)) // Registro de estado de interrupción cruda (Indica fin de conversión)
#define ADC0_ISC_R          (*((volatile uint32_t *)0x4003800C)) // Registro para limpiar la bandera de estado de interrupción
#define ADC0_EMUX_R         (*((volatile uint32_t *)0x40038014)) // Registro multiplexor de eventos de disparo del ADC
#define ADC0_PSSI_R         (*((volatile uint32_t *)0x40038028)) // Registro para iniciar el muestreo por software
#define ADC0_CC_R           (*((volatile uint32_t *)0x40038FC8)) // Registro de configuración de reloj del ADC

// --- SECUENCIADOR 2 (Permite hasta 4 muestras por evento) ---
#define ADC0_SSMUX2_R       (*((volatile uint32_t *)0x40038080)) // Multiplexor de entrada analógica para Secuenciador 2
#define ADC0_SSCTL2_R       (*((volatile uint32_t *)0x40038084)) // Registro de control de la muestra del Secuenciador 2
#define ADC0_SSFIFO2_R      (*((volatile uint32_t *)0x40038088)) // Buffer FIFO de resultados del Secuenciador 2
#define ADC0_SSEMUX2_R      (*((volatile uint32_t *)0x400380B8)) // Multiplexor extendido para seleccionar canales superiores al 15

void ADC0_PLL_Init(void) {
    // 1. Habilitación y estabilización del PLL
    SYSCTL_PLLFREQ0_R |= (1 << 23);                              // Enciende el módulo PLL configurando el bit PLLPWR
    while ((SYSCTL_PLLSTAT_R & 0x01) == 0) {};                   // Entra en un bucle de espera hasta que el hardware indique enganche (lock)

    // 2. Selección de la fuente de reloj para el convertidor
    ADC0_CC_R = 0x01;                                            // Configura el ADC para usar el oscilador interno de precisión (PIOSC) a 16MHz

    // 3. Ahorro de energía
    SYSCTL_PLLFREQ0_R &= ~(1 << 23);                             // Deshabilita el módulo PLL una vez configurado el PIOSC
}

void Joystick_Init(void) {
    volatile uint32_t delay;                                     // Variable para generar retardos de estabilización en inicialización

    // 1. Configuración de Relojes de Hardware
    SYSCTL_RCGCADC_R  |= 0x01;                                   // Habilita el reloj para el módulo ADC0
    SYSCTL_RCGCGPIO_R |= 0x10;                                   // Habilita el reloj para el Puerto E
    while ((SYSCTL_PRADC_R  & 0x01) == 0) {};                    // Espera de confirmación de reloj para el ADC0
    while ((SYSCTL_PRGPIO_R & 0x10) == 0) {};                    // Espera de confirmación de reloj para el Puerto E
    for (delay = 0; delay < 200; delay++);                       // Retardo extra de hardware exigido para la estabilización de los buses

    // 2. Ejecutar secuencia del PLL para habilitar PIOSC
    ADC0_PLL_Init();                                             // Llama a la subrutina para asegurar el reloj interno del convertidor

    // 3. Configuración de pines analógicos PE2 (AIN1) y PE3 (AIN0)
    GPIO_PORTE_DIR_R   &= ~0x0C;                                 // Limpia los bits 2 y 3 para configurar los pines como entradas
    GPIO_PORTE_AFSEL_R |=  0x0C;                                 // Habilita el enrutamiento de hardware alterno en PE2 y PE3
    GPIO_PORTE_DEN_R   &= ~0x0C;                                 // Deshabilita expresamente el circuito digital en esos pines
    GPIO_PORTE_AMSEL_R |=  0x0C;                                 // Conecta los pines a la matriz analógica aislando la lógica digital

    // 4. Configuración del pin digital PE4 (Botón del Joystick)
    GPIO_PORTE_DIR_R   &= ~0x10;                                 // Configura el pin PE4 como entrada digital (Bit 4)
    GPIO_PORTE_AFSEL_R &= ~0x10;                                 // Asegura que PE4 funcione como I/O de propósito general
    GPIO_PORTE_DEN_R   |=  0x10;                                 // Habilita las capacidades del circuito digital en PE4
    GPIO_PORTE_PUR_R   |=  0x10;                                 // Activa la resistencia Pull-Up interna en PE4 para mantenerlo en ALTO por defecto

    // 5. Configuración del motor de muestreo (Secuenciador 2)
    ADC0_ACTSS_R  =  0x00;                                       // Deshabilita todos los secuenciadores para poder reconfigurarlos de forma segura
    ADC0_EMUX_R  &= ~0x0F00;                                     // Limpia el campo EM2 (Bits 11:8) para configurar el disparo por software (PSSI)

    // Configuración de los pasos de muestreo
    ADC0_SSMUX2_R  = 0x0010;                                     // Mapea Muestra 0 al canal AIN0 (Eje X) y Muestra 1 al canal AIN1 (Eje Y)
    ADC0_SSEMUX2_R = 0x0000;                                     // Asegura que se utilicen los canales base (0 a 15), sin multiplexación extendida

    // Configuración de finalización y alertas del secuenciador
    ADC0_SSCTL2_R  = 0x0060;                                     // Muestra 0 sin acción; Muestra 1 emite Interrupción (IE1=1) y marca el final (END1=1)

    // 6. Finalización y Puesta en Marcha
    ADC0_ISC_R    =  0x04;                                       // Escribe un 1 en el bit 2 para limpiar interrupciones falsas del Secuenciador 2
    ADC0_ACTSS_R  =  0x04;                                       // Reactiva exclusivamente el Secuenciador 2 del ADC0
}

void Joystick_Read_XY(uint32_t *xy_values) {
    // 1. Comando de Disparo
    ADC0_PSSI_R = 0x0004;                                        // Escribe un 1 en el bit 2 de PSSI para iniciar la conversión del Secuenciador 2

    // 2. Espera de Conversión
    while((ADC0_RIS_R & 0x04) == 0) {};                          // Bucle bloqueante que monitorea la bandera (Raw Interrupt Status) del Secuenciador 2

    // 3. Extracción de Resultados
    xy_values[0] = ADC0_SSFIFO2_R & 0xFFF;                       // Extrae la primera muestra (AIN0/Eje X) de 12 bits de la cola FIFO
    xy_values[1] = ADC0_SSFIFO2_R & 0xFFF;                       // Extrae la segunda muestra (AIN1/Eje Y) de 12 bits de la cola FIFO

    // 4. Limpieza del Estado
    ADC0_ISC_R = 0x04;                                           // Escribe 1 en ISC para limpiar la bandera y permitir nuevas conversiones
}

uint8_t Joystick_Boton_Presionado(void) {
    if((GPIO_PORTE_DATA_R & 0x10) == 0) {                        // Evalúa si el bit 4 de datos de PE4 está en 0 (Lógica activa baja por Pull-Up)
        return 1;                                                // Retorna 1 indicando confirmación de pulsación física del botón
    }
    return 0;                                                    // Retorna 0 si el botón permanece en estado de reposo (ALTO)
}
