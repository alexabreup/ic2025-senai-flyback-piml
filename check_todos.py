"""
Script para verificar quais arquivos ainda precisam ser preenchidos
"""
from pathlib import Path

def check_file_status(filepath, keywords=['TODO', 'INSTRUÇÕES', 'Copie aqui']):
    """Verifica se arquivo ainda tem TODOs"""
    try:
        content = Path(filepath).read_text(encoding='utf-8')
        has_todo = any(kw in content for kw in keywords)
        lines = len(content.splitlines())
        return has_todo, lines
    except:
        return None, 0

def main():
    files_to_check = [
        ('src/physics/flyback_model.py', 'Modelo Físico'),
        ('src/piml/pinn_simplified.py', 'PINN Simplificado'),
        ('src/acquisition/daq_system.py', 'Sistema de Aquisição'),
        ('firmware/stm32/Core/Src/main.c', 'Firmware STM32'),
        ('docs/hardware_specification.md', 'Especificação Hardware'),
        ('docs/simplified_approach.md', 'Abordagem Simplificada'),
    ]
    
    print("="*70)
    print("STATUS DOS ARQUIVOS - PROJETO PIML FLYBACK")
    print("="*70)
    print()
    
    pending = []
    completed = []
    
    for filepath, description in files_to_check:
        has_todo, lines = check_file_status(filepath)
        
        if has_todo is None:
            status = "❌ ERRO"
            pending.append((filepath, description))
        elif has_todo:
            status = "⏳ PENDENTE"
            pending.append((filepath, description))
        else:
            status = "✅ COMPLETO"
            completed.append((filepath, description))
        
        print(f"{status} {description:30} ({lines:4} linhas)")
        print(f"       {filepath}")
        print()
    
    print("="*70)
    print(f"RESUMO: {len(completed)}/{len(files_to_check)} arquivos completos")
    print("="*70)
    
    if pending:
        print("\n📋 ARQUIVOS PENDENTES:")
        for filepath, description in pending:
            print(f"   • {description}")
            print(f"     → {filepath}")
    else:
        print("\n🎉 TODOS OS ARQUIVOS FORAM IMPORTADOS!")
        print("Execute: python validate_import.py")

if __name__ == "__main__":
    main()
