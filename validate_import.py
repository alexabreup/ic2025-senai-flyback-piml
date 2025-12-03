# validate_import.py
import sys
from pathlib import Path

def validate_structure():
    """Valida estrutura de diretórios"""
    required = [
        'src/physics',
        'src/piml',
        'src/acquisition',
        'docs',
        'firmware/stm32',
        'data',
        'tests'
    ]
    
    missing = []
    for path in required:
        if not Path(path).exists():
            missing.append(path)
    
    if missing:
        print("❌ Diretórios faltando:")
        for m in missing:
            print(f"   - {m}")
        return False
    
    print("✓ Estrutura de diretórios OK")
    return True

def validate_files():
    """Valida arquivos principais"""
    required = [
        'README.md',
        'requirements.txt',
        'src/piml/pinn_simplified.py',
        'docs/hardware_specification.md'
    ]
    
    missing = []
    for file in required:
        if not Path(file).exists():
            missing.append(file)
    
    if missing:
        print("❌ Arquivos faltando:")
        for m in missing:
            print(f"   - {m}")
        return False
    
    print("✓ Arquivos principais OK")
    return True

def validate_imports():
    """Valida imports Python"""
    try:
        import tensorflow as tf
        import numpy as np
        import pandas as pd
        print(f"✓ TensorFlow {tf.__version__}")
        print(f"✓ NumPy {np.__version__}")
        print(f"✓ Pandas {pd.__version__}")
        return True
    except ImportError as e:
        print(f"❌ Erro de import: {e}")
        return False

if __name__ == "__main__":
    print("="*60)
    print("VALIDAÇÃO DE IMPORTAÇÃO")
    print("="*60)
    
    checks = [
        validate_structure(),
        validate_files(),
        validate_imports()
    ]
    
    if all(checks):
        print("\n" + "="*60)
        print("✓✓✓ IMPORTAÇÃO VALIDADA COM SUCESSO! ✓✓✓")
        print("="*60)
        sys.exit(0)
    else:
        print("\n" + "="*60)
        print("❌ IMPORTAÇÃO INCOMPLETA")
        print("="*60)
        sys.exit(1)
