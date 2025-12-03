# Guia de Importação dos Artefatos Claude

## Status da Estrutura

✅ Estrutura de diretórios criada  
✅ Arquivos de configuração criados  
✅ Templates preparados  

## Próximos Passos

### 1. Importar Código Python

Abra cada arquivo abaixo e cole o conteúdo correspondente do Claude:

#### a) Modelo Físico
- **Arquivo:** `src/physics/flyback_model.py`
- **Artefato Claude:** "Modelagem Física Flyback Viper22A"
- **Linhas:** ~350

#### b) PINN Simplificado
- **Arquivo:** `src/piml/pinn_simplified.py`
- **Artefato Claude:** "PIML Simplificado para Viper22A"
- **Linhas:** ~520

#### c) Sistema de Aquisição
- **Arquivo:** `src/acquisition/daq_system.py`
- **Artefato Claude:** "Sistema Integrado com ADS1256"
- **Linhas:** ~650

### 2. Importar Firmware

#### Firmware STM32
- **Arquivo:** `firmware/stm32/Core/Src/main.c`
- **Artefato Claude:** "Firmware STM32 - ADS1256 + Sensores"
- **Linhas:** ~580

### 3. Importar Documentação

#### a) Especificação Hardware
- **Arquivo:** `docs/hardware_specification.md`
- **Artefato Claude:** "Especificação Técnica Completa"
- **Linhas:** ~800

#### b) Abordagem Simplificada
- **Arquivo:** `docs/simplified_approach.md`
- **Artefato Claude:** "Documentação - Abordagem Simplificada"
- **Linhas:** ~900

### 4. Validar Importação

Após importar os arquivos, execute:

```bash
python validate_import.py
```

### 5. Instalar Dependências

```bash
# Criar ambiente virtual (recomendado)
python -m venv venv

# Ativar ambiente
# Windows:
venv\Scripts\activate
# Linux/Mac:
source venv/bin/activate

# Instalar dependências
pip install -r requirements.txt
```

### 6. Testar Instalação

```bash
# Testar imports
python -c "import tensorflow; import numpy; import pandas; print('OK')"

# Executar validação completa
python validate_import.py
```

## Checklist de Importação

- [ ] `src/physics/flyback_model.py` - Modelo físico
- [ ] `src/piml/pinn_simplified.py` - PINN simplificado
- [ ] `src/acquisition/daq_system.py` - Sistema de aquisição
- [ ] `firmware/stm32/Core/Src/main.c` - Firmware STM32
- [ ] `docs/hardware_specification.md` - Especificação hardware
- [ ] `docs/simplified_approach.md` - Abordagem simplificada
- [ ] Ambiente virtual criado
- [ ] Dependências instaladas
- [ ] Validação executada com sucesso

## Estrutura Final

```
ic2025-final/
├── README.md
├── requirements.txt
├── .gitignore
├── validate_import.py
├── IMPORT_GUIDE.md (este arquivo)
│
├── docs/
│   ├── hardware_specification.md
│   └── simplified_approach.md
│
├── src/
│   ├── __init__.py
│   ├── physics/
│   │   ├── __init__.py
│   │   └── flyback_model.py
│   ├── piml/
│   │   ├── __init__.py
│   │   └── pinn_simplified.py
│   ├── acquisition/
│   │   ├── __init__.py
│   │   └── daq_system.py
│   └── utils/
│       └── __init__.py
│
├── firmware/
│   └── stm32/
│       └── Core/
│           ├── Src/
│           │   └── main.c
│           └── Inc/
│
├── notebooks/
├── data/
│   ├── raw/
│   ├── processed/
│   └── models/
└── tests/
```

## Dicas

1. **Use Ctrl+F** no Claude para encontrar os artefatos pelo nome
2. **Copie todo o conteúdo** de cada artefato (incluindo imports)
3. **Mantenha a indentação** ao colar o código
4. **Salve cada arquivo** após colar o conteúdo
5. **Execute a validação** após cada importação importante

## Suporte

Se encontrar problemas:
- Verifique se todos os arquivos foram salvos
- Confirme que a estrutura de diretórios está correta
- Execute `python validate_import.py` para diagnóstico
