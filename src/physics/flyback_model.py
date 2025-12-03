"""
Modelo físico do conversor Flyback com Viper22A

INSTRUÇÕES:
-----------
Copie aqui o conteúdo do artefato Claude:
"Modelagem Física Flyback Viper22A" ou "flyback_physics_model.py"

Este arquivo deve conter:
- Classe FlybackPhysicsModel
- Equações diferenciais do conversor
- Parâmetros do Viper22A
- Métodos de simulação
"""

# Além dos dados brutos, calcular features físicas
data = {
    'V_in': voltage_input,
    'V_out': voltage_output,
    'I_in': current_input,
    'I_out': current_output,
    'Temp': temperature,
    
    # Features derivadas das leis físicas
    'energia_armazenada': 0.5 * L * I_in**2,
    'potencia_transferida': V_out * I_out,
    'eficiencia': (V_out * I_out) / (V_in * I_in),
    'razao_transformacao': V_out / (V_in * duty_cycle),
    'ESR_estimado_simples': ripple_voltage / ripple_current
}