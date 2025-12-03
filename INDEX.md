# 📑 Índice do Projeto - IC2025 PIML Flyback

## 🚀 Começar Aqui

1. **[QUICK_START.md](QUICK_START.md)** - Início rápido (3 passos)
2. **[STATUS.md](STATUS.md)** - Status atual do projeto
3. **[IMPORT_GUIDE.md](IMPORT_GUIDE.md)** - Guia completo de importação

## 📖 Documentação Principal

- **[README.md](README.md)** - Visão geral do projeto
- **[requirements.txt](requirements.txt)** - Dependências Python
- **[.gitignore](.gitignore)** - Arquivos ignorados pelo Git

## 🔧 Scripts Utilitários

### Validação e Setup
- **[validate_import.py](validate_import.py)** - Valida estrutura e dependências
- **[check_todos.py](check_todos.py)** - Verifica arquivos pendentes
- **[setup_project.py](setup_project.py)** - Cria estrutura de diretórios

### Como Usar
```bash
# Verificar o que falta
python check_todos.py

# Validar tudo
python validate_import.py

# Recriar estrutura (se necessário)
python setup_project.py
```

## 📂 Estrutura de Código

### Código Python (src/)

#### Física
- **[src/physics/flyback_model.py](src/physics/flyback_model.py)**
  - Modelo físico do conversor Flyback
  - Equações diferenciais
  - Parâmetros do Viper22A
  - Status: ⏳ Aguardando importação

#### PIML
- **[src/piml/pinn_simplified.py](src/piml/pinn_simplified.py)**
  - Physics-Informed Neural Network
  - Loss functions com física
  - Treinamento do modelo
  - Status: ⏳ Aguardando importação

#### Aquisição de Dados
- **[src/acquisition/daq_system.py](src/acquisition/daq_system.py)**
  - Interface com ADS1256
  - Leitura de sensores
  - Processamento de sinais
  - Status: ⏳ Aguardando importação

#### Utilitários
- **[src/utils/](src/utils/)** - Funções auxiliares

### Firmware (firmware/)

#### STM32
- **[firmware/stm32/Core/Src/main.c](firmware/stm32/Core/Src/main.c)**
  - Firmware completo STM32F103C8T6
  - Driver ADS1256 (SPI)
  - Driver INA219 (I2C)
  - Aquisição e comunicação UART
  - Status: ⏳ Aguardando importação

#### TensorFlow Lite
- **[firmware/tflite/](firmware/tflite/)** - Modelos quantizados para embarcado

## 📚 Documentação Técnica (docs/)

### Hardware
- **[docs/hardware_specification.md](docs/hardware_specification.md)**
  - Especificações do conversor Flyback
  - Detalhes do Viper22A
  - Sistema de aquisição (STM32 + ADS1256)
  - Sensores e esquemáticos
  - Status: ⏳ Aguardando importação

### Metodologia
- **[docs/simplified_approach.md](docs/simplified_approach.md)**
  - Justificativa da abordagem simplificada
  - Arquitetura do modelo PIML
  - Metodologia de treinamento
  - Protocolo de testes
  - Status: ⏳ Aguardando importação

## 📊 Dados (data/)

### Estrutura
```
data/
├── raw/                      # Dados brutos
│   ├── normal_operation/     # Operação normal
│   ├── degraded_components/  # Componentes degradados
│   └── failure_cases/        # Casos de falha
├── processed/                # Dados processados
└── models/                   # Modelos treinados
```

## 🧪 Notebooks (notebooks/)

Diretório para Jupyter notebooks de análise:
- Validação do modelo físico
- Treinamento do PIML
- Análise de resultados
- Testes de deployment

## ✅ Testes (tests/)

Diretório para testes unitários:
- `test_physics.py` - Testes do modelo físico
- `test_pinn.py` - Testes do PIML
- `test_hardware.py` - Testes de integração hardware

## 🎯 Workflow Recomendado

### 1. Importação (Agora)
```bash
# Verificar status
python check_todos.py

# Importar artefatos do Claude
# (seguir IMPORT_GUIDE.md)

# Validar
python validate_import.py
```

### 2. Desenvolvimento
```bash
# Treinar modelo
python src/piml/pinn_simplified.py

# Coletar dados
python src/acquisition/daq_system.py

# Análise
jupyter notebook notebooks/
```

### 3. Testes
```bash
# Executar testes
python -m pytest tests/ -v

# Validar firmware
# (usar STM32CubeIDE)
```

## 📞 Referências Rápidas

### Artefatos do Claude
1. **flyback_physics_model.py** (~350 linhas)
2. **flyback_pinn_model.py** (~420 linhas)
3. **stm32_data_acquisition.py** (~380 linhas)
4. **hardware_integration_system.py** (~650 linhas)
5. **stm32_firmware_ads1256.c** (~580 linhas)
6. **hardware_specification.md** (~800 linhas)
7. **piml_degradation_protocol.md** (~200 linhas)
8. **simplified_piml_viper22a.py** (~520 linhas)
9. **simplified_approach_doc.md** (~900 linhas)

**Total:** ~4.800 linhas

### Mapeamento Artefato → Arquivo

| Artefato Claude | Arquivo Destino |
|----------------|-----------------|
| Modelagem Física Flyback Viper22A | `src/physics/flyback_model.py` |
| PIML Simplificado para Viper22A | `src/piml/pinn_simplified.py` |
| Sistema Integrado com ADS1256 | `src/acquisition/daq_system.py` |
| Firmware STM32 - ADS1256 + Sensores | `firmware/stm32/Core/Src/main.c` |
| Especificação Técnica Completa | `docs/hardware_specification.md` |
| Documentação - Abordagem Simplificada | `docs/simplified_approach.md` |

## 🔗 Links Úteis

- **Paper IEEE:** Zhao et al., "Parameter Estimation of Power Electronic Converters with Physics-informed Machine Learning," IEEE TPEL, 2022
- **Viper22A Datasheet:** STMicroelectronics, Rev 2, 2010
- **TensorFlow Lite Micro:** https://www.tensorflow.org/lite/microcontrollers
- **STM32CubeIDE:** https://www.st.com/en/development-tools/stm32cubeide.html

---

**Navegação:** Use Ctrl+P no KIRO IDE para abrir arquivos rapidamente!
