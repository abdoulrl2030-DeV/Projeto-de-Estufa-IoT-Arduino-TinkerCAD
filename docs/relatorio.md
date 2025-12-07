# Relatório — Projeto Estufa IoT (Arduino + TinkerCAD)

## Resumo
Projeto de uma estufa controlada por Arduino, com monitoramento de temperatura, umidade do ar e umidade do solo. O sistema aciona ventilação automática e irrigação por bomba quando necessário.

## Objetivo
Construir um protótipo funcional que demonstre a automação básica de uma estufa usando sensores simples e atuadores controlados por Arduino. O projeto é pensado para simulação no TinkerCAD e implementação com Arduino UNO.

## Componentes
- Arduino UNO
- Sensor DHT11 (temperatura e umidade)
- Sensor de umidade do solo (módulo analógico)
- 2x Módulos de relé (ventilador e bomba) ou um módulo com canais suficientes
- Bomba submersível pequena (simulada) e ventilador/ventoinha
- Cabos e fonte 5V

## Montagem (resumo)
- DHT11: VCC -> 5V, GND -> GND, DATA -> pino digital 2
- Sensor de solo: VCC -> 5V, GND -> GND, OUT -> A0
- Relé Ventilador: IN -> D8, VCC -> 5V, GND -> GND
- Relé Bomba: IN -> D9, VCC -> 5V, GND -> GND

> Atenção: alguns módulos de relé são "active low" (ligam quando o sinal é LOW). Ajuste a constante `RELAY_ACTIVE_LOW` no código conforme o seu módulo.

## Código
O código principal está em `arduino/estufa.ino`. Ele:
- Lê DHT11 e sensor de solo periodicamente
- Liga/desliga ventilador com base em temperatura e histerese
- Aciona bomba por tempo fixo quando o solo está seco, respeitando um intervalo mínimo entre regas
- Imprime logs no Serial Monitor

## Testes no TinkerCAD
1. Importe os componentes descritos acima no circuito do TinkerCAD.
2. Substitua `diagrama.png` (se estiver usando) pelo diagrama exportado do TinkerCAD.
3. Use o Serial Monitor do TinkerCAD para visualizar leituras e ações do sistema.
4. Ajuste `TEMP_MAX`, `SOIL_THRESHOLD`, e demais parâmetros no arquivo `estufa.ino` conforme o comportamento observado.

## Resultados Esperados
- Quando a temperatura subir acima do limite, o ventilador liga.
- Quando o sensor de solo indicar solo seco, a bomba liga por um curto período e o tempo mínimo entre regas é respeitado.

## Conclusões e Melhorias Futuras
- Adicionar registro de dados (SD card) ou envio via módulo WiFi (ESP8266/ESP32) para monitoramento remoto.
- Implementar interface web ou app para parametrização remota.
- Substituir DHT11 por sensor mais preciso (DHT22 ou sensores industriais) se necessário.

## Referências
- Biblioteca DHT: https://github.com/adafruit/DHT-sensor-library
- TinkerCAD Circuits: https://www.tinkercad.com/circuits
