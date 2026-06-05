/*************************************************************************************************
 * Archivo:       I2C.c
 * Descripción:   Implementación de funciones base para bus I2C0 en modo Maestro, librerías
 * adaptadas para control visual en OLED SSD1315 y lectura/escritura del RTC DS3231.
 *************************************************************************************************/
#include "I2C.h"     // Define las cabeceras operativas del bus I2C y periféricos I2C
#include "SYSTICK.h" // Importa soporte para tiempos de espera de las secuencias visuales

// --- RELOJES DEL SISTEMA ---
#define SYSCTL_RCGCGPIO_R   (*((volatile uint32_t *)0x400FE608)) // Habilitación del reloj del subsistema GPIO
#define SYSCTL_RCGCI2C_R    (*((volatile uint32_t *)0x400FE620)) // Habilitación del reloj del subsistema I2C
#define SYSCTL_PRGPIO_R     (*((volatile uint32_t *)0x400FEA08)) // Registro para chequear preparación del reloj GPIO
#define SYSCTL_PRI2C_R      (*((volatile uint32_t *)0x400FEA20)) // Registro para chequear preparación del reloj I2C

// --- REGISTROS GPIO PUERTO B (Pines PB2 y PB3 para I2C0) ---
#define GPIO_PORTB_AFSEL_R  (*((volatile uint32_t *)0x40059420)) // Selector de función alterna del Puerto B
#define GPIO_PORTB_ODR_R    (*((volatile uint32_t *)0x4005950C)) // Registro de configuración de drenador abierto (Open Drain)
#define GPIO_PORTB_DEN_R    (*((volatile uint32_t *)0x4005951C)) // Habilitación digital de los pines del Puerto B
#define GPIO_PORTB_PCTL_R   (*((volatile uint32_t *)0x4005952C)) // Multiplexor de control del Puerto B

// --- REGISTROS DEL MÓDULO I2C0 (Maestro) ---
#define I2C0_MSA_R          (*((volatile uint32_t *)0x40020000)) // Registro de Dirección de Esclavo (Master Slave Address)
#define I2C0_MCS_R          (*((volatile uint32_t *)0x40020004)) // Registro de Control y Estado (Master Control/Status)
#define I2C0_MDR_R          (*((volatile uint32_t *)0x40020008)) // Registro de Datos (Master Data)
#define I2C0_MTPR_R         (*((volatile uint32_t *)0x4002000C)) // Registro de Período del Temporizador (Baud Rate)
#define I2C0_MRIS_R         (*((volatile uint32_t *)0x40020014)) // Registro de Estado de Interrupción Cruda
#define I2C0_MICR_R         (*((volatile uint32_t *)0x4002001C)) // Registro de Limpieza de Interrupción
#define I2C0_MCR_R          (*((volatile uint32_t *)0x40020020)) // Registro de Configuración Maestro/Esclavo

// MATRIZ DE FUENTE ASCII 5x7: Array constante almacenado en memoria Flash.
// Mapea caracteres desde el espacio (ASCII 32) hasta la letra Z (ASCII 90). Cada elemento representa las columnas de un carácter.
static const uint8_t font5x7[59][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x4F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F}, {0x7F,0x20,0x18,0x20,0x7F},
    {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}
};

// Función local para evaluar el fin de transmisiones y errores de bus
static uint8_t I2C0_Wait(void) {
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Bucle de espera hasta que el hardware levante la bandera de interrupción
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera de interrupción para futuras operaciones
    if(I2C0_MCS_R & 0x02) {                                      // Verifica el bit de Error (Bit 1) en el registro de estado
        I2C0_MCS_R = 0x04;                                       // Envía una condición de STOP (Bit 2) para liberar el bus en caso de fallo
        while(I2C0_MCS_R & 0x01);                                // Espera a que el hardware indique que el bus I2C está inactivo
        return 0;                                                // Retorna 0 (Falso) indicando fracaso en la comunicación
    }
    return 1;                                                    // Retorna 1 (Verdadero) indicando comunicación exitosa
}

void I2C0_Init(void) {
    SYSCTL_RCGCI2C_R |= 0x01;                                    // Habilita el reloj para el módulo I2C0 (Bit 0)
    SYSCTL_RCGCGPIO_R |= 0x02;                                   // Habilita el reloj para el Puerto B (Bit 1)
    while((SYSCTL_PRI2C_R & 0x01) == 0){};                       // Retiene la ejecución hasta confirmación de reloj I2C
    while((SYSCTL_PRGPIO_R & 0x02) == 0){};                      // Retiene la ejecución hasta confirmación de reloj GPIO
    GPIO_PORTB_AFSEL_R |= 0x0C;                                  // Asigna PB2 (SCL) y PB3 (SDA) a función alterna
    GPIO_PORTB_ODR_R |= 0x08;                                    // Configura PB3 (SDA) como drenador abierto para permitir colisiones lógicas
    GPIO_PORTB_DEN_R |= 0x0C;                                    // Habilita las entradas/salidas digitales en PB2 y PB3
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & 0xFFFF00FF) | 0x00002200; // Mapea los pines PB2 y PB3 a I2C (Código 3 del multiplexor)
    I2C0_MCR_R = 0x00000010;                                     // Configura el bloque I2C0 en modo Maestro (Bit 4)
    I2C0_MICR_R = 0x01;                                          // Se asegura de limpiar interrupciones antes del primer uso
    I2C0_MTPR_R = 0x07;                                          // Ajusta el divisor de reloj del I2C para lograr aproximadamente 100 kbps
}

void I2C0_WriteCommand(uint8_t command) {
    I2C0_MICR_R = 0x01;                                          // Limpia banderas de transmisión anteriores
    I2C0_MSA_R = (OLED_I2C_ADDR << 1) & 0xFE;                    // Carga la dirección del OLED desplazada y limpia el bit 0 (Modo Escritura)
    I2C0_MDR_R = 0x00;                                           // Carga el Byte de Control 0x00 (Indica que el siguiente byte es un comando)
    I2C0_MCS_R = 0x03;                                           // Ordena al maestro emitir START y RUN para transmitir el primer byte
    if(I2C0_Wait() == 0) return;                                 // Evalúa si el primer byte fue recibido exitosamente
    I2C0_MDR_R = command;                                        // Carga el comando específico para la pantalla OLED
    I2C0_MCS_R = 0x05;                                           // Ordena al maestro emitir RUN y STOP para concluir la transmisión
    I2C0_Wait();                                                 // Verifica el envío y cierre de la comunicación
}

void I2C0_WriteData(uint8_t data) {
    I2C0_MICR_R = 0x01;                                          // Limpia banderas de transmisión anteriores
    I2C0_MSA_R = (OLED_I2C_ADDR << 1) & 0xFE;                    // Carga la dirección del OLED en modo Escritura
    I2C0_MDR_R = 0x40;                                           // Carga el Byte de Control 0x40 (Indica que el siguiente byte es dato visible)
    I2C0_MCS_R = 0x03;                                           // Ordena al maestro emitir START y RUN
    if(I2C0_Wait() == 0) return;                                 // Verifica si el byte de control fue recibido
    I2C0_MDR_R = data;                                           // Carga el byte correspondiente al encendido de píxeles
    I2C0_MCS_R = 0x05;                                           // Emite RUN y STOP
    I2C0_Wait();                                                 // Verifica el envío de datos
}

void OLED_Init(void) {
    // Rutina estándar de inicialización por datasheet para SSD1306/SSD1315
    I2C0_WriteCommand(0xAE); // Comando: Apagar el display durante configuración
    I2C0_WriteCommand(0x20); // Comando: Configurar modo de direccionamiento de memoria
    I2C0_WriteCommand(0x02); // Argumento: Modo "Page Addressing Mode"
    I2C0_WriteCommand(0x2E); // Comando: Desactivar scroll automático si hubiese quedado habilitado
    I2C0_WriteCommand(0xD5); I2C0_WriteCommand(0x80); // Ajuste de reloj del display
    I2C0_WriteCommand(0xA8); I2C0_WriteCommand(0x37); // MUX Ratio: Ajusta la altura del multiplexado (Apaga líneas basura en pantallas 128x64 recortadas)
    I2C0_WriteCommand(0xD3); I2C0_WriteCommand(0x00); // Display Offset: Sin desplazamiento
    I2C0_WriteCommand(0x40);                          // Start Line: Dirección 0
    I2C0_WriteCommand(0xA1); I2C0_WriteCommand(0xC8); // Re-mapeo de segmentos (Voltea la pantalla horizontal y verticalmente)
    I2C0_WriteCommand(0xDA); I2C0_WriteCommand(0x12); // Configuración de hardware para los pines COM
    I2C0_WriteCommand(0x81); I2C0_WriteCommand(0xCF); // Ajuste del nivel de contraste
    I2C0_WriteCommand(0xD9); I2C0_WriteCommand(0x22); // Periodos de Pre-carga
    I2C0_WriteCommand(0xDB); I2C0_WriteCommand(0x40); // Nivel de deselección VCOMH
    I2C0_WriteCommand(0x8D); I2C0_WriteCommand(0x14); // Habilitar la bomba de carga interna de voltaje
    I2C0_WriteCommand(0xA4); I2C0_WriteCommand(0xA6); // Restablecer visualización (Pixels basados en RAM, no invertidos)
    I2C0_WriteCommand(0xAF); // Comando final: Encender el display
}

void OLED_SetCursor(uint8_t page, uint8_t col) {
    I2C0_WriteCommand(0xB0 | (page & 0x07));                     // Fija la dirección de Página (0-7). Máscara para evitar desbordamiento.
    I2C0_WriteCommand(0x00 | (col & 0x0F));                      // Configura el Nibble inferior (4 bits bajos) de la dirección de Columna
    I2C0_WriteCommand(0x10 | ((col >> 4) & 0x0F));               // Configura el Nibble superior (4 bits altos) de la dirección de Columna
}

void OLED_LimpiarPantalla(void) {
    uint8_t i, j;                                                // Contadores de barrido
    for(i = 0; i < 8; i++) {                                     // Itera a través de las 8 páginas (bancos verticales de 8 píxeles de alto)
        OLED_SetCursor(i, 0);                                    // Posiciona el puntero de escritura al inicio de la página actual
        for(j = 0; j < 132; j++) I2C0_WriteData(0x00);           // Envía el comando de borrado (0x00) a 132 columnas (incluyendo márgenes ocultos)
    }
}

static void OLED_WriteChar(char c) {
    if (c >= 97 && c <= 122) c -= 32;                            // Convierte caracteres de minúscula a mayúscula por limitación de la fuente
    if (c < 32 || c > 90) c = 32;                                // Filtra caracteres no soportados e imprime un espacio (ASCII 32) por defecto

    uint8_t i;
    for (i = 0; i < 5; i++) {                                    // Itera sobre las 5 columnas del arreglo tipográfico
        I2C0_WriteData(font5x7[c - 32][i]);                      // Extrae el valor y lo transmite al buffer gráfico del OLED
    }
    I2C0_WriteData(0x00);                                        // Escribe una columna vacía para dejar espacio visual entre letras
}

static void OLED_Print(const char *text) {
    while (*text != '\0') {                                      // Bucle que recorre la cadena de caracteres hasta encontrar el terminador nulo
        OLED_WriteChar(*text);                                   // Imprime el carácter referenciado por el puntero
        text++;                                                  // Avanza la dirección de memoria hacia el siguiente carácter
    }
}

void OLED_MostrarContrasena(uint8_t digitos[4], uint8_t posicion_cursor) {
    uint8_t i;
    OLED_SetCursor(2, 40);                                       // Ubica el cursor en la Página 2, Columna 40 (Centrado)
    for(i = 0; i < 4; i++) {                                     // Bucle de escritura de los dígitos numéricos
        OLED_WriteChar('0' + digitos[i]);                        // Suma aritmética para convertir entero a valor ASCII e imprimir
        OLED_WriteChar(' ');                                     // Inserta espaciado entre dígitos
    }
    OLED_SetCursor(3, 40);                                       // Baja el cursor a la Página 3 para pintar la barra de selección
    for(i = 0; i < 4; i++) {                                     // Itera debajo de cada dígito previamente impreso
        if(i == posicion_cursor) {                               // Verifica si la iteración coincide con el cursor ingresado
            OLED_WriteChar('-');                                 // Dibuja una línea indicando edición activa
        } else {
            OLED_WriteChar(' ');                                 // Borra cualquier línea previa enviando un espacio
        }
        OLED_WriteChar(' ');                                     // Compensa el espaciado entre los dígitos superiores
    }
}

void OLED_MostrarEstado(uint8_t estado) {
    uint8_t i;

    OLED_SetCursor(7, 0);                                        // Posiciona el cursor en la última página del display
    for(i = 0; i < 132; i++) I2C0_WriteData(0x00);               // Barra en blanco para limpiar notificaciones previas velozmente

    OLED_SetCursor(6, 16);                                       // Posiciona el cursor centrado en la penúltima línea
    switch(estado) {                                             // Evalúa el argumento recibido contra los macros definidos
        case ESTADO_CERRADO:
            OLED_Print("SISTEMA CERRADO");                       // Envía el literal al buffer del display
            break;
        case ESTADO_ABIERTO:
            OLED_Print("PUERTA ABIERTA!");                       // Envía el literal al buffer del display
            break;
        case ESTADO_INTRUSO:
            OLED_Print("ALERTA INTRUSO!");                       // Envía el literal al buffer del display
            break;
    }
}

// --- FUNCIONES PARA MANEJO DEL RTC DS3231 ---
static void BCD_to_ASCII(uint8_t bcd, char *str) {
    str[0] = ((bcd >> 4) & 0x0F) + '0';                          // Extrae la decena BCD (4 bits altos), la convierte a ASCII y asigna
    str[1] = (bcd & 0x0F) + '0';                                 // Extrae la unidad BCD (4 bits bajos), la convierte a ASCII y asigna
}

void I2C0_ObtenerHora(char *buffer) {
    uint8_t seg, min, hora;

    // Configuración inicial y escritura de dirección
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera del bus I2C
    I2C0_MSA_R = (DS3231_I2C_ADDR << 1) & 0xFE;                  // Carga dirección del RTC en modo de escritura
    I2C0_MDR_R = 0x00;                                           // Carga el puntero del registro interno del RTC (0x00 = Segundos)
    I2C0_MCS_R = 0x03;                                           // Genera condición de START y transmite la dirección/puntero (RUN)
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera confirmación del envío
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera de evento I2C

    if(I2C0_MCS_R & 0x02) {                                      // Comprueba si el RTC no respondió (NACK)
        I2C0_MCS_R = 0x04;                                       // Genera condición de STOP de emergencia
        while(I2C0_MCS_R & 0x01);                                // Espera a que el bus quede libre
        buffer[0] = '-'; buffer[1] = '-'; buffer[2] = ':';       // Rellena el buffer con guiones para denotar fallo de lectura
        buffer[3] = '-'; buffer[4] = '-'; buffer[5] = ':';
        buffer[6] = '-'; buffer[7] = '-'; buffer[8] = '\0';
        return;                                                  // Sale de la función de manera anticipada
    }

    // Configuración del bus para recepción
    I2C0_MSA_R = (DS3231_I2C_ADDR << 1) | 0x01;                  // Cambia la dirección al modo Lectura (Bit 0 en ALTO)

    // Lectura de los Segundos
    I2C0_MCS_R = 0x0B;                                           // START + RUN + ACK (Indica que desea seguir leyendo)
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera a recibir el byte
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera
    seg = I2C0_MDR_R;                                            // Almacena el valor bruto (en formato BCD) en la variable local

    // Lectura de los Minutos
    I2C0_MCS_R = 0x09;                                           // RUN + ACK (Sigue leyendo consecutivamente desde el puntero automático)
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera a recibir el byte
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera
    min = I2C0_MDR_R;                                            // Almacena el valor bruto en la variable local

    // Lectura de las Horas
    I2C0_MCS_R = 0x05;                                           // RUN + STOP + NACK (Indica al esclavo que es el último byte solicitado)
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera a recibir el byte
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera
    hora = I2C0_MDR_R;                                           // Almacena el valor bruto de las horas en la variable local

    // Formateo del resultado hacia el buffer de caracteres
    BCD_to_ASCII(hora & 0x3F, &buffer[0]);                       // Enmascara la hora para forzar formato 24h y extrae a posiciones 0 y 1
    buffer[2] = ':';                                             // Asigna separador gráfico
    BCD_to_ASCII(min & 0x7F, &buffer[3]);                        // Enmascara minutos y extrae a posiciones 3 y 4
    buffer[5] = ':';                                             // Asigna separador gráfico
    BCD_to_ASCII(seg & 0x7F, &buffer[6]);                        // Enmascara segundos y extrae a posiciones 6 y 7
    buffer[8] = '\0';                                            // Termina formalmente la cadena de caracteres
}

// Función auxiliar para convertir valores Decimales a Binary Coded Decimal
static uint8_t DEC_to_BCD(uint8_t dec) {
    return ((dec / 10) << 4) | (dec % 10);                       // Separa la decena, la desplaza 4 bits a la izquierda y acopla la unidad
}

void I2C0_ConfigurarHora(uint8_t hora, uint8_t min, uint8_t seg) {
    I2C0_MICR_R = 0x01;                                          // Asegura que las banderas I2C estén limpias
    I2C0_MSA_R = (DS3231_I2C_ADDR << 1) & 0xFE;                  // Dirección del RTC en modo de escritura

    // 1. Escritura del registro base de configuración
    I2C0_MDR_R = 0x00;                                           // Se establece como puntero base el Registro 0x00 (Segundos)
    I2C0_MCS_R = 0x03;                                           // Emite START y RUN
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera comprobación
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera

    // 2. Escritura de Segundos
    I2C0_MDR_R = DEC_to_BCD(seg);                                // Convierte el entero decimal a codificación BCD
    I2C0_MCS_R = 0x01;                                           // Emite RUN (Sin Start ni Stop, continua la ráfaga de datos)
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera confirmación del esclavo
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera

    // 3. Escritura de Minutos
    I2C0_MDR_R = DEC_to_BCD(min);                                // Convierte y prepara minutos para la transmisión
    I2C0_MCS_R = 0x01;                                           // Emite RUN para avanzar al siguiente registro (0x01)
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera transmisión
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera

    // 4. Escritura de Horas y Fin
    I2C0_MDR_R = DEC_to_BCD(hora) & 0x3F;                        // Convierte y enmascara asegurando el formato de 24 horas (Registro 0x02)
    I2C0_MCS_R = 0x05;                                           // Emite RUN y finalmente STOP para liberar el bus I2C
    while((I2C0_MRIS_R & 0x01) == 0){};                          // Espera conclusión final
    I2C0_MICR_R = 0x01;                                          // Limpia la bandera residual
}
