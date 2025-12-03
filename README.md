# Estimação de Parâmetros em Flyback com PIML

## Projeto de Iniciação Científica SENAI 2025

**Aluno:** Alexandre de Abreu Pereira  
**Orientador:** Prof. Luis Carlos Canno

### Resumo

Sistema de predição de falhas em conversores Flyback utilizando Physics-Informed Machine Learning (PIML), baseado no trabalho de Zhao et al. (2022) adaptado para topologias isoladas com CI Viper22A.

### Hardware

- **Conversor:** Flyback 10W com Viper22A (STMicroelectronics)
- **DAQ:** STM32F103C8T6 + ADS1256 (24-bit ADC)
- **Sensores:** INA219 (I²C), ZMPT101B, SCT-013-020
- **Medições:** V_out, I_out, ripple (apenas secundário)

### Quick Start

```bash
# Instalar dependências
pip install -r requirements.txt

# Treinar modelo
python src/piml/pinn_simplified.py

# Coletar dados
python src/acquisition/daq_system.py
```

### Estrutura

```
docs/       - Documentação técnica
src/        - Código Python (física + PIML + aquisição)
firmware/   - Código STM32 + TFLite
notebooks/  - Jupyter notebooks para análise
data/       - Datasets e modelos treinados
```

### Referências

[1] Zhao et al., "Parameter Estimation of Power Electronic Converters with Physics-informed Machine Learning," IEEE TPEL, 2022.

[2] Viper22A Datasheet, STMicroelectronics, Rev 2, 2010.
