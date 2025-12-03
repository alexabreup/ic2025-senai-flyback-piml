"""
Script para criar estrutura completa do projeto PIML Flyback
"""
import os
from pathlib import Path

def create_structure():
    """Cria estrutura de diretórios"""
    print("Criando estrutura de diretórios...")
    
    dirs = [
        'docs',
        'src/physics',
        'src/piml',
        'src/acquisition',
        'src/utils',
        'firmware/stm32/Core/Src',
        'firmware/stm32/Core/Inc',
        'firmware/tflite',
        'notebooks',
        'data/raw/normal_operation',
        'data/raw/degraded_components',
        'data/raw/failure_cases',
        'data/processed',
        'data/models',
        'tests'
    ]
    
    for d in dirs:
        Path(d).mkdir(parents=True, exist_ok=True)
        print(f"  ✓ {d}")
    
    # Criar .gitkeep em diretórios vazios
    for d in ['data/raw/normal_operation', 'data/raw/degraded_components', 
              'data/raw/failure_cases', 'data/processed', 'data/models']:
        (Path(d) / '.gitkeep').touch()
    
    print()

if __name__ == "__main__":
    print("="*60)
    print("SETUP PROJETO IC2025 - PIML FLYBACK")
    print("="*60)
    print()
    create_structure()
    print("✓ Estrutura criada com sucesso!")
    print()
    print("Execute agora: python validate_import.py")
    print("="*60)
