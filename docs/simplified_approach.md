# Abordagem Simplificada PIML

**INSTRUÇÕES:**
Copie aqui o conteúdo do artefato Claude:
"Documentação - Abordagem Simplificada" ou "simplified_approach_doc.md"

Este documento deve conter:
- Justificativa da abordagem simplificada
- Arquitetura do modelo PIML
- Metodologia de treinamento
- Protocolo de testes

---

# Abordagem Simplificada PIML para Flyback com Viper22A
## Explorando Características Fixas do CI para Reduzir Complexidade

---

## 🎯 Filosofia da Simplificação

### Comparação: Paper Original vs Nossa Abordagem

| Aspecto | Paper IEEE (Buck) | Nossa Abordagem (Flyback+Viper22A) |
|---------|-------------------|-----------------------------------|
| **Topologia** | Buck não isolado | Flyback isolado |
| **Controlador** | Discreto (ajustável) | Viper22A integrado (fixo) |
| **Frequência** | Variável | **60 kHz FIXA** |
| **Medições** | i_L(t), V_out(t) osciloscópio | V_out, I_out, ripple (DC+AC) |
| **Localização** | Primário acessível | **Apenas secundário** |
| **Isolação** | Não | Sim (galvânica) |
| **Parâmetros estimados** | 4 (ESR, C, L, R_L) | 3 (ESR, L_prim, R_total) |
| **Inputs** | 2 (corrente + tensão) | **3 (tensão + corrente + ripple)** |

---

## 💡 Insights Chave do Viper22A

### 1. Características FIXAS (do Datasheet)

O Viper22A tem parâmetros **conhecidos e imutáveis**:

```python
# Constantes do CI (não precisam ser estimadas!)
f_switching = 60_000 Hz  # Oscilador interno fixo
I_drain_max = 0.7 A      # Limite de corrente (typ)
GID = 560                # Ganho IFB→ID interno
V_DD_on = 14.5 V         # Threshold startup
V_DD_off = 8.0 V         # Threshold shutdown
R_DS_on = 17 Ω           # @ 25°C
```

**Implicação:** Não precisamos estimar esses parâmetros!

### 2. Current-Mode Control Interno

O Viper22A possui um **comparador de corrente interno** (datasheet página 8-9):

```
            ┌─────────────┐
I_drain ───→│  Sense      │
            │  MOSFET     │──→ I_sense
I_FB    ───→│  (GID=560)  │
            │  Comparator │──→ PWM OFF quando:
            │  (0.23V ref)│    R2·(Is + IFB) = 0.23V
            └─────────────┘
```

**Equação fundamental (datasheet página 9):**
```
I_drain = GID × (0.23V/R2 - I_FB)
I_drain_max = 560 × (0.23V/230Ω + 0.23V/1000Ω) ≈ 0.7A
```

**Implicação:** A corrente de pico é **autorregulada** pelo CI!

### 3. Modo DCM Predominante

Em baixa potência (7-12W), o Viper22A opera **naturalmente em DCM**:

```
                 I_prim
                   ▲
    I_pk           │    ╱╲
                   │   ╱  ╲
                   │  ╱    ╲
                   │ ╱      ╲___________
                   │╱
    ───────────────┴─────────────────────→ t
                   │◄─Ton──►│◄──Toff────►│
                   │        │            │
                  ON       OFF          OFF
```

**Características DCM:**
- Corrente cai a zero antes do próximo ciclo
- Duty cycle auto-ajustado pela carga
- Energia transferida por pulso: E = ½·L·I_pk²

**Implicação:** Modelo físico simplificado!

---

## 🔬 Estratégia de Medição Mínima

### Medições Requeridas (APENAS 3!)

```
┌────────────────────────────────────────────────────┐
│              SECUNDÁRIO (Isolado)                  │
│                                                    │
│  ┌──────────┐                                     │
│  │  INA219  │ ──→ V_out (DC): 11-13V              │
│  │  (I²C)   │ ──→ I_out (DC): 0-1A                │
│  └──────────┘                                     │
│                                                    │
│  ┌──────────┐                                     │
│  │ ADS1256  │ ──→ ripple_pp: análise forma onda   │
│  │ (CH3)    │     (100-500 mV pico-a-pico)        │
│  └──────────┘                                     │
│                                                    │
└────────────────────────────────────────────────────┘
                       │
                       ↓
              ┌─────────────────┐
              │  PINN Model     │
              │  (STM32)        │
              └─────────────────┘
                       │
                       ↓
         ┌──────────────────────────┐
         │ Parâmetros Estimados:    │
         │ - ESR (capacitor)        │
         │ - L_prim (transformador) │
         │ - R_losses (total)       │
         └──────────────────────────┘
```

### Por que APENAS 3 medições?

**1. V_out e I_out (INA219):**
- Mede potência de saída: P_out = V_out × I_out
- Componente DC estável
- Alta precisão: ±0.5%

**2. ripple_pp (ADS1256):**
- **Indicador DIRETO de ESR degradado**
- Ripple = I_out × ESR + componente capacitiva
- ESR aumenta → ripple aumenta
- Resolução 24-bit detecta variações mínimas

### O que NÃO precisa ser medido:

❌ **Corrente do primário:** Inferida via balanço energético  
❌ **Duty cycle:** Estimado via relação V_out/V_in  
❌ **Frequência:** Fixa em 60 kHz (oscilador Viper22A)  
❌ **Temperatura junção:** Proteção interna do Viper22A  

---

## 📐 Modelo Físico Simplificado

### Equações Fundamentais

#### 1. Balanço de Energia (Lei Primária)

```python
# Energia armazenada no primário por ciclo
E_stored = 0.5 × L_prim × I_pk²

# Energia entregue à carga por ciclo
E_output = (V_out × I_out) / f_sw

# Perdas por ciclo
P_ESR = I_out² × ESR
P_copper = I_pk² × R_losses × (duty/2)  # Fator forma triangular
E_losses = (P_ESR + P_copper) / f_sw

# Lei de conservação
E_stored = E_output + E_losses  # Resíduo ≈ 0
```

**Loss PINN:**
```python
loss_energy = |E_stored - E_output - E_losses| / E_stored
```

#### 2. Ripple de Tensão (Indicador ESR)

```python
# Componente ESR (dominante em DCM)
ripple_ESR = I_out × ESR

# Componente capacitivo
ΔI_capacitor = I_out × (1 - duty)
ripple_cap = ΔI_capacitor / (f_sw × C_out)

# Ripple total
ripple_total = ripple_ESR + ripple_cap
```

**Loss PINN:**
```python
loss_ripple = |ripple_measured - ripple_total| / ripple_measured
```

#### 3. Limite de Corrente (Proteção Viper22A)

```python
# Corrente de pico inferida
I_pk = (V_in × duty × T_sw) / L_prim

# Não pode exceder limite do CI
I_pk ≤ 0.7A  # Datasheet típico
```

**Loss PINN:**
```python
loss_current = max(0, I_pk - 0.7) × 10  # Penalidade alta
```

#### 4. Relação de Transferência DCM

```python
# Flyback em DCM
V_out = (N × V_in_dc × duty) / (1 - duty)

# Onde:
# N = relação de transformação (ex: 10:1)
# V_in_dc = V_in_rms × √2 (após retificação)
# duty = estimado da operação
```

**Loss PINN:**
```python
loss_voltage = |V_out_measured - V_out_calculated| / V_out_measured
```

---

## 🧠 Arquitetura da Rede Neural

### Estrutura Ultra-Compacta

```
Input Layer (3 neurônios)
    [V_out, I_out, ripple_pp]
           ↓
    ┌─────────────┐
    │  Dense 32   │  tanh
    │  (hidden1)  │
    └─────────────┘
           ↓
    ┌─────────────┐
    │  Dense 32   │  tanh
    │  (hidden2)  │
    └─────────────┘
           ↓
    ┌─────────────┐
    │  Dense 3    │  linear + clipping
    │  (output)   │
    └─────────────┘
           ↓
Output Layer (3 neurônios)
    [ESR, L_prim, R_losses]
```

### Comparação de Complexidade

| Aspecto | Paper Original | Nossa Implementação |
|---------|----------------|---------------------|
| **Inputs** | 2 | 3 |
| **Hidden layers** | 3 (64-64-32) | 2 (32-32) |
| **Outputs** | 4 | 3 |
| **Total params** | ~10,000 | ~3,000 |
| **Inferência** | ~15 ms | **~5 ms** |
| **Memória Flash** | ~40 KB | **~15 KB** |
| **RAM** | ~10 KB | **~5 KB** |

**Vantagem:** Cabe confortavelmente no STM32F103C8T6!

---

## 🔧 Implementação STM32

### Firmware Simplificado

```c
// Aquisição a cada 100ms (10 Hz)
void acquire_and_predict(void) {
    // 1. Ler INA219 (I²C)
    float V_out = INA219_GetVoltage();
    float I_out = INA219_GetCurrent();
    
    // 2. Amostrar ripple (ADS1256)
    float ripple_buffer[100];
    for (int i = 0; i < 100; i++) {
        ripple_buffer[i] = ADS1256_ReadChannel(3);
        delay_us(50);  // 20 kHz amostragem
    }
    float ripple_pp = calc_peak_to_peak(ripple_buffer, 100);
    
    // 3. Preparar inputs
    float inputs[3] = {V_out, I_out, ripple_pp};
    
    // 4. Inferência TFLite
    float outputs[3];
    tflite_invoke(inputs, outputs);
    
    // 5. Extrair parâmetros
    float ESR = outputs[0];
    float L_prim = outputs[1];
    float R_losses = outputs[2];
    
    // 6. Calcular saúde
    float health = calc_health_index(ESR, L_prim, R_losses);
    
    // 7. Ação se crítico
    if (health < 0.5) {
        trigger_maintenance_alarm();
    }
}
```

### Taxa de Atualização

```
Medição:    100 ms (10 Hz)
Inferência: ~5 ms
Overhead:   ~10 ms
Total:      ~115 ms por ciclo completo

Latência aceitável para predição de falhas!
```

---

## 📊 Dataset e Treinamento

### Coleta de Dados

#### Cenários de Operação

| Condição | V_out [V] | I_out [A] | ESR [Ω] | Ripple [mV] | Amostras |
|----------|-----------|-----------|---------|-------------|----------|
| **Normal** | 11.8-12.2 | 0.1-1.0 | 0.15-0.25 | 80-150 | 300 |
| **Degradado 1** | 11.6-12.0 | 0.1-0.9 | 0.30-0.50 | 180-280 | 200 |
| **Degradado 2** | 11.4-11.8 | 0.1-0.8 | 0.60-1.00 | 350-500 | 150 |
| **Crítico** | 11.0-11.6 | 0.1-0.7 | 1.20-1.80 | 600-900 | 100 |

**Total: 750 amostras** (vs. milhares no ML puro!)

#### Ground Truth (Ponte LCR Zoyi)

Para validação, medir componentes **fora do circuito**:

```
1. Remover capacitor C_out
2. Medir com ponte LCR @ 100 kHz:
   - ESR (resistência série)
   - C (capacitância)
   - tan δ (fator de dissipação)
3. Documentar em planilha
4. Reinstalar componente
5. Coletar dados in-circuit
```

### Protocolo de Degradação Acelerada

**Capacitores (ESR):**
```
Método 1: Envelhecimento térmico
- 85°C por 24h → ESR +20%
- 85°C por 96h → ESR +100%
- 85°C por 200h → ESR +200%

Método 2: Ripple stress
- I_ripple = 2× nominal
- Temperatura: 60°C
- Duração: 50h, 100h, 200h
```

**Transformador (L_prim, R):**
```
Método: Ciclos térmicos
- Operação plena: 30 min (aquece)
- Resfriamento: 10 min
- Repetir: 500×, 1000×, 2000× ciclos

Medições a cada 100 ciclos:
- L_prim @ 100 kHz
- R_DC enrolamentos
- Acoplamento
```

### Treinamento

```python
# Hiperparâmetros otimizados
BATCH_SIZE = 16          # Menor batch (menos dados)
LEARNING_RATE = 0.001    # Adam
EPOCHS = 50              # Convergência rápida
LAMBDA_PHYSICS = 0.5     # Peso da loss física

# Early stopping
PATIENCE = 10            # Parar se não melhorar

# Data augmentation
- Ruído gaussiano: σ = 0.01 × valor
- Jitter temporal: ±2%
```

---

## 🎓 Contribuição Científica

### Diferencial para o Artigo

**Título sugerido:**
> "Estimação de Parâmetros em Conversores Flyback Isolados Utilizando Physics-Informed Neural Networks com Medições Mínimas do Secundário"

**Abstract - Pontos principais:**

1. **Adaptação de PIML para conversores isolados**
   - Paper original: Buck não isolado
   - Nossa contribuição: Flyback com isolação galvânica

2. **Redução drástica de sensores**
   - Paper original: 2 medições (i_L, V_out) com osciloscópio
   - Nossa abordagem: 3 medições DC/AC simples, sem primário

3. **Exploração de características fixas do controlador**
   - Viper22A: f_sw fixa, corrente limitada internamente
   - Simplifica modelo físico e reduz parâmetros

4. **Implementação embarcada completa**
   - STM32 (mesma fabricante do Viper22A)
   - Inferência <5ms, memória <20KB
   - Deploy real em sistema de 10W

5. **Validação com degradação acelerada**
   - Protocolo com ponte LCR para ground truth
   - Componentes envelhecidos termicamente
   - Demonstração de predição 50-100h antecipada

### Seções do Paper

```
I. INTRODUÇÃO
   - Contexto: manutenção preditiva em eletrônica de potência
   - Limitação de abordagens de ML puro
   - Vantagens de PIML

II. TRABALHOS RELACIONADOS
   - Zhao et al. 2022 (Buck com PIML) ← BASE
   - Outros métodos de estimação de parâmetros
   - Gap: conversores isolados com medições limitadas

III. FUNDAMENTAÇÃO
   A. Conversor Flyback e Viper22A
   B. Physics-Informed Neural Networks
   C. Modelo físico simplificado

IV. METODOLOGIA PROPOSTA
   A. Estratégia de medição mínima
   B. Arquitetura PINN adaptada
   C. Função de loss híbrida
   D. Inferência das variáveis não medidas

V. IMPLEMENTAÇÃO
   A. Hardware: ADS1256 + STM32 + INA219
   B. Firmware para aquisição
   C. Conversão TensorFlow Lite
   D. Deploy embarcado

VI. VALIDAÇÃO EXPERIMENTAL
   A. Bancada de testes
   B. Protocolo de degradação
   C. Coleta de dataset (750 amostras)
   D. Medições com ponte LCR (ground truth)

VII. RESULTADOS
   A. Acurácia de estimação (ESR, L, R)
   B. Comparação: PIML vs ML puro vs Analítico
   C. Capacidade preditiva de falhas
   D. Performance embarcada (latência, memória)

VIII. DISCUSSÃO
   A. Eficiência de dados (750 vs 5000 amostras)
   B. Generalização para outras potências
   C. Limitações e trabalhos futuros

IX. CONCLUSÃO
```

---

## ✅ Checklist de Implementação

### Fase 1: Hardware (2 semanas)
- [ ] Montar fonte Flyback com Viper22A (referência AN1889 ST)
- [ ] Integrar INA219 no secundário
- [ ] Conectar ADS1256 canal 3 para ripple
- [ ] Validar medições com multímetro/osciloscópio
- [ ] Verificar isolação galvânica

### Fase 2: Firmware STM32 (2 semanas)
- [ ] Driver INA219 (I²C)
- [ ] Driver ADS1256 (SPI)
- [ ] Rotina de cálculo ripple peak-to-peak
- [ ] Buffer circular para formas de onda
- [ ] UART para transmissão PC
- [ ] Teste standalone 24h

### Fase 3: Modelo PIML (3 semanas)
- [ ] Implementar física do Flyback em Python
- [ ] Criar classe PINN simplificada
- [ ] Validar losses físicas com casos conhecidos
- [ ] Gerar dataset sintético (1000 amostras)
- [ ] Treinar modelo inicial
- [ ] Validar convergência

### Fase 4: Coleta de Dados (4 semanas)
- [ ] Protocolo de operação normal (3 dias)
- [ ] Envelhecimento térmico capacitores (1 semana)
- [ ] Ciclos térmicos transformador (2 semanas)
- [ ] Medições ponte LCR (ground truth)
- [ ] Organizar dataset final (750+ amostras)

### Fase 5: Treinamento Final (1 semana)
- [ ] Treinar com dados reais
- [ ] Hyperparameter tuning
- [ ] Validação cruzada
- [ ] Teste com componentes degradados reais
- [ ] Métricas: MAE, MAPE, R²

### Fase 6: Deploy Embarcado (2 semanas)
- [ ] Converter modelo para TFLite
- [ ] Quantização int8
- [ ] Integrar TFLite Micro no STM32
- [ ] Testar inferência em tempo real
- [ ] Validar latência <10ms
- [ ] Memória Flash <20KB, RAM <5KB

### Fase 7: Validação Final (2 semanas)
- [ ] Testes com 5 fontes diferentes
- [ ] Validação 24h contínuas
- [ ] Induzir falhas controladas
- [ ] Verificar predição antecipada (50-100h)
- [ ] Documentar casos de uso

### Fase 8: Documentação (3 semanas)
- [ ] Escrita do artigo científico
- [ ] Figuras e gráficos
- [ ] Revisão bibliográfica completa
- [ ] Preparação de apresentação
- [ ] Submissão COBEP/ECCE

**TOTAL: ~19 semanas (~5 meses)**

---

## 🚀 Próximos Passos Imediatos

1. **Esta semana:**
   - Montar protótipo Flyback + Viper22A
   - Validar medições básicas (V_out, I_out, ripple)
   - Documentar schematic

2. **Próxima semana:**
   - Implementar drivers STM32 (INA219 + ADS1256)
   - Primeira coleta de dados em operação normal
   - Validar com osciloscópio

3. **Em 2 semanas:**
   - Treinar modelo PIML com dados sintéticos
   - Validar física com simulação SPICE
   - Preparar protocolo de degradação

Quer que eu crie algum código adicional? Por exemplo:
- Firmware STM32 completo otimizado?
- Scripts de análise de dados coletados?
- Notebook Jupyter para visualização?
- Código de conversão TFLite?