# Especificação Técnica do Hardware

**INSTRUÇÕES:**
Copie aqui o conteúdo do artefato Claude:
"Especificação Técnica Completa do Hardware" ou "hardware_specification.md"

Este documento deve conter:
- Especificações do conversor Flyback
- Detalhes do Viper22A
- Sistema de aquisição (STM32 + ADS1256)
- Sensores utilizados
- Esquemáticos e diagramas

---

# Especificação Técnica do Hardware
## Sistema de Aquisição PIML para Conversor Flyback com Viper22A

---

## 📊 Visão Geral do Sistema

```
┌─────────────────────────────────────────────────────────────────────┐
│                    CONVERSOR FLYBACK VIPER22A                       │
│                                                                     │
│  AC Input ──→ [Retificador] ──→ [Viper22A + Transformador] ──→ DC Output │
│      ↓                                    ↓                    ↓    │
│   ZMPT101B                          Sensores                 INA219 │
│   SCT-013                          Temperatura                      │
└─────────────────────────────────────────────────────────────────────┘
                                     │
                                     ↓
┌─────────────────────────────────────────────────────────────────────┐
│             SISTEMA DE AQUISIÇÃO DE DADOS                           │
│                                                                     │
│  ┌──────────────┐     ┌──────────────┐     ┌──────────────┐      │
│  │   ADS1256    │────→│ STM32F103C8T6│────→│   PC/Cloud   │      │
│  │  24-bit ADC  │ SPI │ (Blue Pill)  │ UART│   Analysis   │      │
│  └──────────────┘     └──────────────┘     └──────────────┘      │
│         ↑                    ↑                                     │
│  AC Sensors             I²C (INA219)                               │
└─────────────────────────────────────────────────────────────────────┘
```

---

## 🔌 Componentes Principais

### 1. Microcontrolador: STM32F103C8T6 (Blue Pill)

**Especificações:**
- CPU: ARM Cortex-M3 @ 72 MHz
- Flash: 64 KB (realmente 128 KB na maioria das placas)
- RAM: 20 KB
- ADC interno: 2× 12-bit, 1 MSPS (usado como backup)
- Timers: 4× 16-bit
- I²C: 2 interfaces
- SPI: 2 interfaces
- UART: 3 interfaces

**Pinout utilizado:**

| Pino | Função | Conexão |
|------|--------|---------|
| PA4 | SPI1_NSS | ADS1256 CS |
| PA5 | SPI1_SCK | ADS1256 SCLK |
| PA6 | SPI1_MISO | ADS1256 DOUT |
| PA7 | SPI1_MOSI | ADS1256 DIN |
| PA3 | GPIO_Input | ADS1256 DRDY |
| PB6 | I2C1_SCL | INA219 SCL |
| PB7 | I2C1_SDA | INA219 SDA |
| PA9 | USART1_TX | USB-Serial (PC) |
| PA10 | USART1_RX | USB-Serial (PC) |
| GND | Ground | Comum |
| 3.3V | Power | Alimentação |

---

### 2. ADC de Alta Precisão: ADS1256

**Especificações TI ADS1256:**
- Resolução: 24 bits (16.777.216 níveis)
- Taxa de amostragem: 30 kSPS (ajustável: 2.5 a 30 kSPS)
- Canais: 8 single-ended ou 4 diferenciais
- PGA: Ganho programável 1, 2, 4, 8, 16, 32, 64
- Tensão de referência: 2.5V (externa, alta precisão)
- Interface: SPI (máx 1.92 MHz)
- DNL/INL: ±1 LSB típico
- Ruído: 0.19 µVrms @ 2.5 SPS, ganho 1
- CMRR: 100 dB típico
- Alimentação: 5V analógico + 3.3V digital

**Configuração de Canais:**

| Canal | Sensor | Medição | Range | Ganho |
|-------|--------|---------|-------|-------|
| AIN0 | ZMPT101B | V_in AC | 0-3.3V | 1× |
| AIN1 | SCT-013-020 | I_in AC | 0-3.3V | 1× |
| AIN2 | Termopar K | Temperatura | 0-100mV | 32× |
| AIN3 | Divisor | V_out ripple | 0-3.3V | 1× |
| AIN4 | - | Reserva | - | - |
| AIN5 | - | Reserva | - | - |
| AIN6 | - | Reserva | - | - |
| AIN7 | - | Reserva | - | - |
| AINCOM | - | Referência comum | - | - |

**Conexões:**

```
ADS1256 Module          STM32F103C8T6
─────────────────      ───────────────
VCC (5V)        ──→    5V
AVDD (5V)       ──→    5V
DVDD (3.3V)     ──→    3.3V
GND/AGND/DGND   ──→    GND
SCLK            ←──    PA5 (SPI1_SCK)
DIN             ←──    PA7 (SPI1_MOSI)
DOUT            ──→    PA6 (SPI1_MISO)
CS              ←──    PA4 (GPIO)
DRDY            ──→    PA3 (GPIO_Input)
RESET           ──→    3.3V (pull-up)
PDWN            ──→    3.3V (sempre on)
```

---

### 3. Sensor DC: INA219

**Especificações Texas Instruments INA219:**
- Tensão de barramento: 0-26V (suporta até 32V)
- Corrente: ±3.2A (com shunt 0.1Ω)
- Resolução tensão: 4 mV
- Resolução corrente: configurável (0.1 mA típico)
- Interface: I²C (endereço padrão 0x40)
- Precisão: ±0.5% típico
- Medição de potência: calculada internamente
- Alimentação: 3.0-5.5V

**Aplicação no projeto:**
- **V_out:** Medição de tensão no barramento DC de saída
- **I_out:** Medição de corrente de carga
- **P_out:** Cálculo automático de potência

**Configuração:**
```c
// Para shunt de 0.1Ω e corrente máxima 2A
Calibration = 4096
Current LSB = 61 µA (2A / 32768)
Power LSB = 1.22 mW (20 × Current LSB)
```

**Conexões:**

```
INA219 Module           STM32F103C8T6
─────────────────      ───────────────
VCC             ──→    3.3V
GND             ──→    GND
SCL             ──→    PB6 (I2C1_SCL)
SDA             ──→    PB7 (I2C1_SDA)
VIN+            ──→    V_out+ (após diodo)
VIN-            ──→    Shunt 0.1Ω
Shunt           ──→    Carga (GND)
```

**Esquema de conexão com carga:**
```
V_out (+12V) ──→ [INA219 VIN+] ──→ [Shunt 0.1Ω] ──→ [INA219 VIN-] ──→ Carga
```

---

### 4. Sensor AC Tensão: ZMPT101B

**Especificações:**
- Tipo: Transformador de tensão miniatura
- Relação de transformação: 1000:1 (típica)
- Faixa de medição: 0-250V AC (RMS)
- Saída: Tensão AC proporcional (0-5V pico, offset em VCC/2)
- Precisão: ±1% (após calibração)
- Largura de banda: 50Hz - 1kHz
- Isolação: 3kV
- Alimentação: 5V

**Circuito de condicionamento integrado no módulo:**
```
AC Input → [Transformador] → [Retificador de precisão] → [Offset VCC/2] → Output
```

**Conversão de tensão:**
```
V_AC_real = (V_ADC - V_offset) × Fator_calibração × Relação_transformação
V_offset = 1.65V (para alimentação 3.3V) ou 2.5V (para 5V)
Fator_calibração ≈ 1.0 (ajustar empiricamente)
```

**Conexões:**

```
ZMPT101B Module         ADS1256 / STM32
───────────────────    ─────────────────
VCC             ──→    5V
GND             ──→    GND
AC Input L      ──→    Fase da rede (após fusível)
AC Input N      ──→    Neutro da rede
Output (Signal) ──→    ADS1256 AIN0
```

⚠️ **ATENÇÃO:** Trabalha com tensão de rede (127/220V AC). Usar isolação adequada!

---

### 5. Sensor AC Corrente: SCT-013-020

**Especificações Yhdc SCT-013-020:**
- Tipo: Transformador de corrente (CT) não invasivo
- Corrente máxima: 20A AC RMS
- Relação de transformação: 1000:1 (2000 turns)
- Saída: Corrente (requer burden resistor)
- Precisão: ±3% @ 10%-120% da escala
- Diâmetro do cabo: até 13 mm
- Isolação: 1kV
- Frequência: 50-60Hz

**Circuito de condicionamento necessário:**

```
SCT-013 (Current Output) → [Burden Resistor 200Ω] → [Offset VCC/2] → ADC
                                    ↓
                              [Capacitor 10µF]
                              [Zener 3.3V proteção]
```

**Componentes externos:**
- **R_burden:** 200Ω, 1/4W
- **C_filter:** 10 µF eletrolítico
- **R_bias:** 2× 10kΩ (divisor VCC/2)
- **Zener:** 3.3V (proteção)

**Conversão de corrente:**
```
I_secondary = V_burden / R_burden
I_primary = I_secondary × Turns_ratio
I_AC_real = I_primary × Fator_calibração

Para R_burden = 200Ω e 20A máximo:
V_burden_max = (20A / 1000) × 200Ω = 4V (excede 3.3V!)
Solução: usar R_burden = 150Ω → V_max = 3V
```

**Conexões:**

```
SCT-013-020            Circuito conditioning    ADS1256
──────────────────    ─────────────────────    ────────
Jack 3.5mm (tip)  →   [200Ω to GND]       →   ADS1256 AIN1
Jack 3.5mm (ring) →   [Bias VCC/2]        →   (comum)
Clamp             →   Cabo de alimentação AC (não invasivo)
```

---

### 6. Sensor de Temperatura: Termopar Tipo K

**Especificações:**
- Tipo: Termopar K (Chromel-Alumel)
- Faixa de temperatura: -200°C a +1350°C
- Sensibilidade: ~41 µV/°C
- Tempo de resposta: <1s (depende da sonda)
- Precisão: ±2.2°C ou ±0.75% (o maior)

**Condicionamento de sinal necessário:**

```
Termopar K → [Amplificador de instrumentação] → [Filtro RC] → ADS1256 (Gain 32×)
              Ganho: 100-200×                     fc = 10Hz
```

**Opções de amplificação:**

**Opção 1: Amplificador dedicado MAX31855 (recomendado)**
- CI completo com compensação de junta fria
- Saída digital SPI
- Resolução: 0.25°C
- Custo: ~R$ 30

**Opção 2: Amplificador de instrumentação AD8221**
- Ganho configurável (R_gain)
- Alta CMRR (100 dB)
- Baixo offset (25 µV max)
- Requer compensação externa de junta fria

**Opção 3: ADS1256 com ganho 32× (usado no projeto)**
- Ganho: 32× (suficiente para 41 µV/°C → 1.3 mV/°C)
- Filtro digital integrado
- Compensação de junta fria via DS18B20 ou LM35

**Conexões (usando AD8221):**

```
Termopar K          AD8221              ADS1256
──────────────     ──────────────      ────────
(+) ──→ IN+        VOUT        ──→     AIN2
(-) ──→ IN-        REF         ──→     AINCOM
        R_gain=500Ω (G=100)    
        VCC = 5V
        GND common
```

**Compensação de junta fria:**
- Sensor DS18B20 ou LM35 próximo aos terminais
- Correção via software: T_real = T_medido + (T_junta - T_ref)

---

## 📐 Especificações de Medição

### Tabela Resumo de Sensores

| Parâmetro | Sensor | Interface | Resolução | Precisão | Taxa |
|-----------|--------|-----------|-----------|----------|------|
| **V_in AC** | ZMPT101B | ADS1256 CH0 | 24-bit | ±1% | 1 kHz |
| **I_in AC** | SCT-013-020 | ADS1256 CH1 | 24-bit | ±3% | 1 kHz |
| **V_out DC** | INA219 | I²C | 4 mV | ±0.5% | 100 Hz |
| **I_out DC** | INA219 | I²C | 0.1 mA | ±0.5% | 100 Hz |
| **Temperatura** | Termopar K | ADS1256 CH2 | 0.01°C | ±2°C | 10 Hz |
| **Ripple V_out** | Divisor | ADS1256 CH3 | 24-bit | ±1% | 1 kHz |

---

## 🔧 Calibração e Testes

### 1. Calibração do ZMPT101B

**Equipamento necessário:**
- Multímetro True RMS calibrado
- Variac (transformador variável)

**Procedimento:**
1. Aplicar tensão conhecida (ex: 127V AC)
2. Medir com multímetro de referência: V_ref
3. Ler valor do ADC: V_adc
4. Calcular fator: `K = V_ref / V_adc`
5. Repetir para 3 pontos (50V, 127V, 220V)
6. Usar média dos fatores

**Fórmula de conversão calibrada:**
```python
V_AC_real = (V_ADC - offset) * K * turns_ratio
```

### 2. Calibração do SCT-013-020

**Equipamento:**
- Alicate amperímetro True RMS calibrado
- Carga resistiva conhecida

**Procedimento:**
1. Passar corrente conhecida pelo cabo (ex: 5A)
2. Medir com alicate de referência: I_ref
3. Ler valor do ADC: V_adc
4. Calcular: `I_adc = (V_adc - offset) / R_burden * turns_ratio`
5. Fator de calibração: `K = I_ref / I_adc`
6. Repetir para 3 pontos (1A, 5A, 10A)

### 3. Calibração do INA219

**Equipamento:**
- Multímetro 4-wire para resistência de shunt
- Fonte de corrente calibrada

**Procedimento:**
1. Medir R_shunt exato com 4-wire (ex: 0.0982Ω)
2. Aplicar corrente conhecida (ex: 1.000A)
3. Ler registrador do INA219
4. Ajustar valor de calibração no firmware
5. Verificar linearidade de 0.1A a 2A

### 4. Calibração do Termopar K

**Equipamento:**
- Banho termostático ou bloco de calibração
- Termômetro de referência PT100

**Procedimento:**
1. Mergulhar termopar e PT100 em banho a 0°C (gelo)
2. Ler V_adc: deve ser ~0V (referência)
3. Aquecer para 50°C, 75°C, 100°C
4. Plotar curva V_adc vs T_ref
5. Ajustar coeficientes de linearização

---

## ⚡ Alimentação do Sistema

### Esquema de alimentação:

```
+12V DC ──┬──→ [Regulador 5V] ──┬──→ 5V (ZMPT101B, ADS1256_AVDD)
          │                     └──→ [Regulador 3.3V] ──→ 3.3V (STM32, ADS1256_DVDD, INA219)
          └──→ [Isolador DC-DC] ──→ ±12V (Amplificador termopar)
```

**Componentes:**
- **U1:** LM7805 ou AMS1117-5.0 (5V @ 1A)
- **U2:** AMS1117-3.3 (3.3V @ 800mA)
- **U3:** TMR1212 (isolado, ±12V para amp. termopar, opcional)

**Consumo estimado:**
- STM32F103C8T6: 50 mA @ 72MHz
- ADS1256: 5 mA (analógico) + 2 mA (digital)
- INA219: 1 mA
- Sensores: 50 mA (total)
- **Total:** ~110 mA @ 5V + 50 mA @ 3.3V

---

## 🛡️ Proteções e Segurança

### 1. Isolação Galvânica

**Primário (rede elétrica):**
- ZMPT101B: isolação 3kV integrada ✓
- SCT-013: isolação 1kV (clamp não invasivo) ✓

**Secundário (circuito de medição):**
- Isolador USB (ADUM4160 ou similar) - **recomendado**
- Evita ground loops e protege PC

### 2. Proteções de Entrada

**Tensão AC (ZMPT101B):**
- Fusível: 1A rápido (antes do transformador)
- Varistor: 275V AC (proteção contra surtos)

**Corrente AC (SCT-013):**
- Zener 3.3V bidirecional (proteção ADC)
- Resistor série 100Ω (limitação)

**ADC (ADS1256):**
- Clamp diodes internos aos rails
- Resistores série 1kΩ em todas as entradas
- Capacitores 100nF de filtragem

### 3. Proteção Software

```c
// Limites físicos
#define V_IN_MAX     300.0f  // 300V AC
#define I_IN_MAX     15.0f   // 15A AC
#define V_OUT_MAX    20.0f   // 20V DC
#define I_OUT_MAX    3.0f    // 3A DC
#define TEMP_MAX     150.0f  // 150°C

// Validação em tempo real
if (sample.V_in_rms > V_IN_MAX || 
    sample.I_in_rms > I_IN_MAX ||
    sample.temperature > TEMP_MAX) {
    trigger_alarm();
    disable_acquisition();
}
```

---

## 📦 Lista de Materiais (BOM)

### Componentes Principais

| Item | Descrição | Qtd | Preço Unit. | Total |
|------|-----------|-----|-------------|-------|
| U1 | STM32F103C8T6 Blue Pill | 1 | R$ 25 | R$ 25 |
| U2 | ADS1256 Module 24-bit | 1 | R$ 180 | R$ 180 |
| U3 | INA219 Module | 1 | R$ 15 | R$ 15 |
| U4 | ZMPT101B Module | 1 | R$ 12 | R$ 12 |
| U5 | SCT-013-020 (20A) | 1 | R$ 35 | R$ 35 |
| U6 | Termopar Tipo K | 1 | R$ 20 | R$ 20 |
| U7 | AD8221 ou MAX31855 | 1 | R$ 30 | R$ 30 |
| U8 | LM7805 regulador 5V | 1 | R$ 3 | R$ 3 |
| U9 | AMS1117-3.3 | 1 | R$ 2 | R$ 2 |

### Componentes Passivos

| Item | Descrição | Qtd | Total |
|------|-----------|-----|-------|
| R1-R10 | Resistores diversos | 20 | R$ 5 |
| C1-C10 | Capacitores diversos | 15 | R$ 8 |
| D1-D4 | Diodos proteção | 4 | R$ 4 |
| F1 | Fusível 1A rápido | 1 | R$ 2 |
| RV1 | Varistor 275V | 1 | R$ 3 |

### Conectores e Mecânica

| Item | Descrição | Qtd | Total |
|------|-----------|-----|-------|
| J1 | Borne 2 vias (AC in) | 1 | R$ 5 |
| J2 | Borne 2 vias (DC out) | 1 | R$ 5 |
| J3 | Conector termopar | 1 | R$ 8 |
| J4 | USB Micro (programação) | 1 | R$ 3 |
| - | PCB personalizado | 1 | R$ 50 |
| - | Caixa plástica | 1 | R$ 25 |

**CUSTO TOTAL ESTIMADO: R$ 440**

---

## 📸 Layout Sugerido da PCB

```
 ┌─────────────────────────────────────────────────────┐
 │                                                     │
 │  [PWR]  [STM32]       [ADS1256]      [DISPLAYS]    │
 │   ┌─┐   ┌────┐         ┌────┐         ┌─────┐     │
 │   │ │   │    │         │    │         │ LED │     │
 │   │ │   │    │  SPI    │    │   I2C   │     │     │
 │   │ │   │    │ ──────→ │    │ ───→    │OLED │     │
 │   └─┘   └────┘         └────┘         └─────┘     │
 │    ↓       ↓              ↑              ↑         │
 │  [5V]   [UART]         [Analog]      [Status]     │
 │  [3.3V]  to PC          Inputs                     │
 │                                                     │
 │  [AC_IN] [INA219] [THERMO] [SCT-013] [ZMPT101B]   │
 │   ┌──┐    ┌───┐    ┌───┐    ┌───┐      ┌───┐     │
 │   │  │    │   │    │   │    │   │      │   │     │
 │   └──┘    └───┘    └───┘    └───┘      └───┘     │
 │                                                     │
 └─────────────────────────────────────────────────────┘
```

**Camadas:**
- Top: Componentes e sinais de dados
- Bottom: GND plane + sinais de potência
- Espessura: 1.6mm
- Acabamento: ENIG ou HASL

---

## ✅ Checklist de Montagem

- [ ] Soldar componentes SMD primeiro (se houver)
- [ ] Soldar reguladores de tensão e testar: 5V e 3.3V OK
- [ ] Soldar STM32 e programar bootloader teste (LED pisca)
- [ ] Soldar ADS1256 e testar comunicação SPI
- [ ] Soldar INA219 e testar comunicação I²C
- [ ] Conectar ZMPT101B e testar leitura AC
- [ ] Conectar SCT-013 com burden resistor e testar
- [ ] Conectar termopar e amplificador
- [ ] Calibrar todos os sensores com instrumentos de referência
- [ ] Testar aquisição completa por 24h contínuas
- [ ] Validar medições com carga real (fonte Flyback)

---

Este documento especifica completamente o hardware do seu sistema. Quer que eu crie também:
- Esquemático detalhado no formato KiCad?
- Script de validação de hardware?
- Guia de troubleshooting passo-a-passo?
