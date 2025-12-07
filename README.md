# Projeto-de-Estufa-IoT-Arduino-TinkerCAD
Projeto de Estufa IoT – Arduino + TinkerCAD

Estrutura do repositório:

```
estufa-iot/
│── README.md
│── /circuito/
│     ├── README.md (instruções para o diagrama)
│     └── diagrama.svg (placeholder — substitua por `diagrama.png` exportado do TinkerCAD)
│── /arduino/
│     └── estufa.ino
│── /docs/
│     └── relatorio.md
└── LICENSE
```

Como usar
- Abra o circuito no TinkerCAD Circuits e conecte os sensores conforme descrito em `docs/relatorio.md`.
- Substitua `circuito/diagrama.svg` pelo arquivo `diagrama.png` exportado do TinkerCAD, se desejar.
- Abra `arduino/estufa.ino` no Arduino IDE (ou no editor do TinkerCAD) e carregue no Arduino (ou inicie a simulação).

Dependências
- Biblioteca DHT (instalar via Library Manager do Arduino IDE) para o sensor DHT11.

Observações
- Ajuste constantes como `TEMP_MAX` e `SOIL_THRESHOLD` no arquivo `estufa.ino` conforme seu circuito e sensores.

Boa experimentação! Substitua os arquivos placeholder pelo diagrama real exportado do TinkerCAD.

Sketch ESP (MQTT/HTTP)
- Foi adicionado um sketch alternativo para placas ESP8266/ESP32 em `arduino/estufa_esp_mqtt.ino`.
- Dependências: `PubSubClient`, `DHT sensor library`. Configure `WIFI_SSID`, `WIFI_PASS` e `MQTT_SERVER` no topo do arquivo antes de compilar.
- O sketch publica telemetria em `estufa/telemetry/...` e subscreve `estufa/control/fan` e `estufa/control/pump` para controle remoto.

Se preferir que eu adicione instruções para configurar um broker MQTT local (Mosquitto) ou exemplos de cliente, diga qual opção prefere.
