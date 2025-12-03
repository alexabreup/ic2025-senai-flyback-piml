/*
 * Firmware STM32 para sistema PIML Flyback
 * 
 * INSTRUÇÕES:
 * -----------
 * Copie aqui o conteúdo do artefato Claude:
 * "Firmware STM32 - ADS1256 + Sensores" ou "stm32_firmware_ads1256.c"
 * 
 * Este arquivo deve conter:
 * - Configuração do STM32F103C8T6
 * - Driver ADS1256 (SPI)
 * - Driver INA219 (I2C)
 * - Aquisição de dados
 * - Comunicação UART
 */

/**
 * @file main.c
 * @brief Firmware STM32F103C8T6 para Sistema PIML Flyback
 * 
 * Hardware:
 * - ADS1256: ADC 24-bit via SPI1
 * - INA219: Medição DC via I²C1
 * - ZMPT101B: Tensão AC via ADS1256 CH0
 * - SCT-013-020: Corrente AC via ADS1256 CH1
 * - Termopar K: Temperatura via ADS1256 CH2
 * - UART1: Comunicação com PC (115200 baud)
 * 
 * @author Alexandre Pereira
 * @date 2025
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <math.h>

/* ========================================================================= */
/* CONFIGURAÇÕES E DEFINES                                                   */
/* ========================================================================= */

// ADS1256 Commands
#define ADS1256_CMD_WAKEUP   0x00
#define ADS1256_CMD_RDATA    0x01
#define ADS1256_CMD_RDATAC   0x03
#define ADS1256_CMD_SDATAC   0x0F
#define ADS1256_CMD_RREG     0x10
#define ADS1256_CMD_WREG     0x50
#define ADS1256_CMD_SELFCAL  0xF0
#define ADS1256_CMD_SYNC     0xFC
#define ADS1256_CMD_STANDBY  0xFD
#define ADS1256_CMD_RESET    0xFE

// ADS1256 Registers
#define ADS1256_REG_STATUS   0x00
#define ADS1256_REG_MUX      0x01
#define ADS1256_REG_ADCON    0x02
#define ADS1256_REG_DRATE    0x03

// ADS1256 Data Rates
#define ADS1256_DRATE_30000SPS  0xF0
#define ADS1256_DRATE_15000SPS  0xE0
#define ADS1256_DRATE_7500SPS   0xD0
#define ADS1256_DRATE_3750SPS   0xC0
#define ADS1256_DRATE_2000SPS   0xB0
#define ADS1256_DRATE_1000SPS   0xA1

// ADS1256 Gain Settings
#define ADS1256_GAIN_1    0x00
#define ADS1256_GAIN_2    0x01
#define ADS1256_GAIN_4    0x02
#define ADS1256_GAIN_8    0x03
#define ADS1256_GAIN_16   0x04
#define ADS1256_GAIN_32   0x05
#define ADS1256_GAIN_64   0x06

// INA219 Registers
#define INA219_REG_CONFIG       0x00
#define INA219_REG_SHUNTVOLTAGE 0x01
#define INA219_REG_BUSVOLTAGE   0x02
#define INA219_REG_POWER        0x03
#define INA219_REG_CURRENT      0x04
#define INA219_REG_CALIBRATION  0x05

#define INA219_ADDRESS          0x40

// Configurações de aquisição
#define SAMPLES_PER_CYCLE       200
#define BUFFER_SIZE             256
#define VREF                    2.5f
#define ADC_RESOLUTION          16777216.0f  // 2^24

/* ========================================================================= */
/* ESTRUTURAS DE DADOS                                                       */
/* ========================================================================= */

typedef struct {
    float V_in_rms;
    float I_in_rms;
    float V_out;
    float I_out;
    float P_in;
    float P_out;
    float temperature;
    float ripple_pp;
    float efficiency;
    float power_factor;
    uint32_t timestamp;
} FlybackSample_t;

typedef struct {
    int32_t ch0_buffer[BUFFER_SIZE];  // ZMPT101B
    int32_t ch1_buffer[BUFFER_SIZE];  // SCT-013
    int32_t ch2_buffer[BUFFER_SIZE];  // Termopar
    int32_t ch3_buffer[BUFFER_SIZE];  // Ripple V_out
    uint16_t buffer_index;
} ADCBuffers_t;

/* ========================================================================= */
/* VARIÁVEIS GLOBAIS                                                         */
/* ========================================================================= */

SPI_HandleTypeDef hspi1;
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart1;
TIM_HandleTypeDef htim2;

ADCBuffers_t adc_buffers;
FlybackSample_t current_sample;

/* ========================================================================= */
/* PROTÓTIPOS DE FUNÇÕES                                                     */
/* ========================================================================= */

void SystemClock_Config(void);
void GPIO_Init(void);
void SPI1_Init(void);
void I2C1_Init(void);
void UART1_Init(void);
void TIM2_Init(void);

// ADS1256 Functions
void ADS1256_Init(void);
void ADS1256_WriteReg(uint8_t reg, uint8_t value);
uint8_t ADS1256_ReadReg(uint8_t reg);
void ADS1256_SetChannel(uint8_t positive, uint8_t negative);
int32_t ADS1256_ReadData(void);
void ADS1256_WaitDRDY(void);

// INA219 Functions
void INA219_Init(void);
uint16_t INA219_Read(uint8_t reg);
void INA219_Write(uint8_t reg, uint16_t value);
float INA219_GetVoltage(void);
float INA219_GetCurrent(void);

// Processing Functions
void Process_ACMeasurements(void);
void Calculate_RMS(int32_t* buffer, uint16_t size, float* rms);
float Calculate_PowerFactor(int32_t* v_buffer, int32_t* i_buffer, uint16_t size);
float Thermocouple_K_Conversion(float voltage_mv);

/* ========================================================================= */
/* MAIN                                                                      */
/* ========================================================================= */

int main(void) {
    HAL_Init();
    SystemClock_Config();
    
    // Inicializar periféricos
    GPIO_Init();
    SPI1_Init();
    I2C1_Init();
    UART1_Init();
    TIM2_Init();
    
    // Inicializar sensores
    ADS1256_Init();
    INA219_Init();
    
    // Mensagem inicial
    char msg[100];
    sprintf(msg, "\r\n=== Sistema PIML Flyback Iniciado ===\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
    
    // Loop principal
    while (1) {
        // 1. Coletar amostras AC (múltiplos ciclos)
        for (uint16_t i = 0; i < SAMPLES_PER_CYCLE; i++) {
            // Canal 0: ZMPT101B (V_in AC)
            ADS1256_SetChannel(0, 8);  // CH0 vs AINCOM
            adc_buffers.ch0_buffer[i] = ADS1256_ReadData();
            
            // Canal 1: SCT-013 (I_in AC)
            ADS1256_SetChannel(1, 8);
            adc_buffers.ch1_buffer[i] = ADS1256_ReadData();
            
            // Canal 2: Termopar
            if (i == 0) {  // Apenas primeira amostra
                ADS1256_SetChannel(2, 8);
                adc_buffers.ch2_buffer[0] = ADS1256_ReadData();
            }
            
            // Canal 3: Ripple V_out
            ADS1256_SetChannel(3, 8);
            adc_buffers.ch3_buffer[i] = ADS1256_ReadData();
            
            HAL_Delay(1);  // ~1ms entre amostras
        }
        
        // 2. Ler INA219 (medições DC)
        current_sample.V_out = INA219_GetVoltage();
        current_sample.I_out = INA219_GetCurrent();
        current_sample.P_out = current_sample.V_out * current_sample.I_out;
        
        // 3. Processar medições AC
        Process_ACMeasurements();
        
        // 4. Calcular parâmetros derivados
        current_sample.efficiency = (current_sample.P_out / current_sample.P_in) * 100.0f;
        
        // 5. Transmitir dados via UART (formato CSV)
        sprintf(msg, "%.2f,%.4f,%.2f,%.3f,%.2f,%.2f,%.1f,%.3f,%.2f,%.3f\r\n",
                current_sample.V_in_rms,
                current_sample.I_in_rms,
                current_sample.V_out,
                current_sample.I_out,
                current_sample.P_in,
                current_sample.P_out,
                current_sample.temperature,
                current_sample.ripple_pp,
                current_sample.efficiency,
                current_sample.power_factor);
        
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
        
        current_sample.timestamp = HAL_GetTick();
    }
}

/* ========================================================================= */
/* ADS1256 IMPLEMENTATION                                                    */
/* ========================================================================= */

void ADS1256_Init(void) {
    // Reset
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);  // CS low
    HAL_Delay(10);
    
    uint8_t cmd = ADS1256_CMD_RESET;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    HAL_Delay(10);
    
    ADS1256_WaitDRDY();
    
    // Configurar data rate (30kSPS)
    ADS1256_WriteReg(ADS1256_REG_DRATE, ADS1256_DRATE_30000SPS);
    
    // Configurar ganho (1x)
    ADS1256_WriteReg(ADS1256_REG_ADCON, ADS1256_GAIN_1);
    
    // Auto-calibração
    cmd = ADS1256_CMD_SELFCAL;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    HAL_Delay(50);
    
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);  // CS high
}

void ADS1256_WriteReg(uint8_t reg, uint8_t value) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    
    uint8_t cmd[3];
    cmd[0] = ADS1256_CMD_WREG | (reg & 0x0F);
    cmd[1] = 0x00;  // Write 1 register
    cmd[2] = value;
    
    HAL_SPI_Transmit(&hspi1, cmd, 3, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

uint8_t ADS1256_ReadReg(uint8_t reg) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    
    uint8_t cmd[2];
    cmd[0] = ADS1256_CMD_RREG | (reg & 0x0F);
    cmd[1] = 0x00;
    
    HAL_SPI_Transmit(&hspi1, cmd, 2, HAL_MAX_DELAY);
    
    uint8_t value;
    HAL_SPI_Receive(&hspi1, &value, 1, HAL_MAX_DELAY);
    
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    return value;
}

void ADS1256_SetChannel(uint8_t positive, uint8_t negative) {
    uint8_t mux = (positive << 4) | negative;
    ADS1256_WriteReg(ADS1256_REG_MUX, mux);
    
    // SYNC + WAKEUP para aplicar mudança
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    uint8_t cmd[2] = {ADS1256_CMD_SYNC, ADS1256_CMD_WAKEUP};
    HAL_SPI_Transmit(&hspi1, cmd, 2, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

int32_t ADS1256_ReadData(void) {
    ADS1256_WaitDRDY();
    
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    
    uint8_t cmd = ADS1256_CMD_RDATA;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    
    uint8_t data[3];
    HAL_SPI_Receive(&hspi1, data, 3, HAL_MAX_DELAY);
    
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    
    // Converter 24-bit complemento de 2 para int32
    int32_t result = ((int32_t)data[0] << 16) | ((int32_t)data[1] << 8) | data[2];
    
    // Extend sign
    if (result & 0x800000) {
        result |= 0xFF000000;
    }
    
    return result;
}

void ADS1256_WaitDRDY(void) {
    uint32_t timeout = HAL_GetTick() + 100;
    while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3) == GPIO_PIN_SET) {
        if (HAL_GetTick() > timeout) break;
    }
}

/* ========================================================================= */
/* INA219 IMPLEMENTATION                                                     */
/* ========================================================================= */

void INA219_Init(void) {
    // Configuração: 32V bus, ±0.4A range, 12-bit, 1 sample
    uint16_t config = 0x219F;  // 0010 0001 1001 1111
    INA219_Write(INA219_REG_CONFIG, config);
    
    // Calibração para shunt de 0.1Ω
    // Cal = 0.04096 / (Current_LSB * R_shunt)
    // Current_LSB = Max_Current / 32768 = 2A / 32768 ≈ 61µA
    // Cal = 0.04096 / (0.000061 * 0.1) ≈ 6717
    INA219_Write(INA219_REG_CALIBRATION, 6717);
}

uint16_t INA219_Read(uint8_t reg) {
    uint8_t data[2];
    HAL_I2C_Mem_Read(&hi2c1, INA219_ADDRESS << 1, reg, 1, data, 2, HAL_MAX_DELAY);
    return (data[0] << 8) | data[1];
}

void INA219_Write(uint8_t reg, uint16_t value) {
    uint8_t data[2];
    data[0] = (value >> 8) & 0xFF;
    data[1] = value & 0xFF;
    HAL_I2C_Mem_Write(&hi2c1, INA219_ADDRESS << 1, reg, 1, data, 2, HAL_MAX_DELAY);
}

float INA219_GetVoltage(void) {
    uint16_t raw = INA219_Read(INA219_REG_BUSVOLTAGE);
    raw >>= 3;  // Remove lower 3 bits
    return (float)raw * 0.004f;  // 4mV per LSB
}

float INA219_GetCurrent(void) {
    int16_t raw = (int16_t)INA219_Read(INA219_REG_CURRENT);
    return (float)raw * 0.001f;  // 1mA per LSB (após calibração)
}

/* ========================================================================= */
/* PROCESSAMENTO DE SINAIS                                                   */
/* ========================================================================= */

void Process_ACMeasurements(void) {
    float v_rms, i_rms;
    
    // Calcular RMS de tensão AC (ZMPT101B)
    Calculate_RMS(adc_buffers.ch0_buffer, SAMPLES_PER_CYCLE, &v_rms);
    current_sample.V_in_rms = v_rms * 1000.0f;  // Aplicar fator de escala
    
    // Calcular RMS de corrente AC (SCT-013)
    Calculate_RMS(adc_buffers.ch1_buffer, SAMPLES_PER_CYCLE, &i_rms);
    current_sample.I_in_rms = i_rms * 5.0f;  // Aplicar fator de escala
    
    // Calcular potência de entrada
    current_sample.power_factor = Calculate_PowerFactor(
        adc_buffers.ch0_buffer,
        adc_buffers.ch1_buffer,
        SAMPLES_PER_CYCLE
    );
    
    float P_apparent = current_sample.V_in_rms * current_sample.I_in_rms;
    current_sample.P_in = P_apparent * current_sample.power_factor;
    
    // Processar termopar
    float temp_voltage_mv = ((float)adc_buffers.ch2_buffer[0] / ADC_RESOLUTION) * 
                            VREF * 1000.0f;
    current_sample.temperature = Thermocouple_K_Conversion(temp_voltage_mv);
    
    // Calcular ripple pico-a-pico
    int32_t max_ripple = adc_buffers.ch3_buffer[0];
    int32_t min_ripple = adc_buffers.ch3_buffer[0];
    for (uint16_t i = 1; i < SAMPLES_PER_CYCLE; i++) {
        if (adc_buffers.ch3_buffer[i] > max_ripple) max_ripple = adc_buffers.ch3_buffer[i];
        if (adc_buffers.ch3_buffer[i] < min_ripple) min_ripple = adc_buffers.ch3_buffer[i];
    }
    current_sample.ripple_pp = ((float)(max_ripple - min_ripple) / ADC_RESOLUTION) * VREF;
}

void Calculate_RMS(int32_t* buffer, uint16_t size, float* rms) {
    float sum_squares = 0.0f;
    float mean = 0.0f;
    
    // Calcular média (DC offset)
    for (uint16_t i = 0; i < size; i++) {
        float voltage = ((float)buffer[i] / ADC_RESOLUTION) * VREF;
        mean += voltage;
    }
    mean /= size;
    
    // Calcular RMS (remover DC)
    for (uint16_t i = 0; i < size; i++) {
        float voltage = ((float)buffer[i] / ADC_RESOLUTION) * VREF;
        float ac_value = voltage - mean;
        sum_squares += ac_value * ac_value;
    }
    
    *rms = sqrtf(sum_squares / size);
}

float Calculate_PowerFactor(int32_t* v_buffer, int32_t* i_buffer, uint16_t size) {
    float v_mean = 0.0f, i_mean = 0.0f;
    
    // Calcular médias
    for (uint16_t i = 0; i < size; i++) {
        v_mean += ((float)v_buffer[i] / ADC_RESOLUTION) * VREF;
        i_mean += ((float)i_buffer[i] / ADC_RESOLUTION) * VREF;
    }
    v_mean /= size;
    i_mean /= size;
    
    // Calcular potência real e aparente
    float P_real = 0.0f;
    float V_rms_sq = 0.0f;
    float I_rms_sq = 0.0f;
    
    for (uint16_t i = 0; i < size; i++) {
        float v = ((float)v_buffer[i] / ADC_RESOLUTION) * VREF - v_mean;
        float i_val = ((float)i_buffer[i] / ADC_RESOLUTION) * VREF - i_mean;
        
        P_real += v * i_val;
        V_rms_sq += v * v;
        I_rms_sq += i_val * i_val;
    }
    
    float P_apparent = sqrtf(V_rms_sq / size) * sqrtf(I_rms_sq / size) * size;
    
    if (P_apparent > 0.0f) {
        return P_real / P_apparent;
    }
    return 1.0f;
}

float Thermocouple_K_Conversion(float voltage_mv) {
    // Conversão simplificada para termopar tipo K
    // Sensibilidade: ~41 µV/°C
    // voltage_mv já está amplificado (gain = 100)
    
    float voltage_uv = voltage_mv * 10.0f;  // Remover ganho de 100x
    float temp_celsius = voltage_uv / 41.0f;  // 41 µV/°C
    
    return temp_celsius + 25.0f;  // Adicionar temperatura de referência
}

/* ========================================================================= */
/* INICIALIZAÇÃO DE PERIFÉRICOS                                              */
/* ========================================================================= */

void SystemClock_Config(void) {
    // Configurar clock para 72MHz
    // (Código gerado pelo CubeMX)
}

void GPIO_Init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // CS do ADS1256 (PA4)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    
    // DRDY do ADS1256 (PA3)
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void SPI1_Init(void) {
    __HAL_RCC_SPI1_CLK_ENABLE();
    
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;  // ~1MHz
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    
    HAL_SPI_Init(&hspi1);
}

void I2C1_Init(void) {
    __HAL_RCC_I2C1_CLK_ENABLE();
    
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 400000;  // 400kHz Fast Mode
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    
    HAL_I2C_Init(&hi2c1);
}

void UART1_Init(void) {
    __HAL_RCC_USART1_CLK_ENABLE();
    
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    
    HAL_UART_Init(&huart1);
}

void TIM2_Init(void) {
    // Timer para base de tempo (opcional)
    __HAL_RCC_TIM2_CLK_ENABLE();
    
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 7200 - 1;  // 72MHz / 7200 = 10kHz
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 10 - 1;  // 10kHz / 10 = 1kHz interrupt
    
    HAL_TIM_Base_Init(&htim2);
    HAL_TIM_Base_Start_IT(&htim2);
}

/* Retargeting printf para UART */
int _write(int file, char *ptr, int len) {
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
}