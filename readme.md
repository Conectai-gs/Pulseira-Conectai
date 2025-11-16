# Conectaí Pulseira IoT (ESP32 + FIWARE)**  
> *Solução IoT integrada ao ecossistema FIWARE para monitorar atividade de profissionais autônomos no contexto do Futuro do Trabalho.*

#  Visão Geral do Projeto

O **Conectaí Pulseira IoT** é um dispositivo vestível criado com **ESP32**, capaz de monitorar movimento, tempo de trabalho e entradas do usuário.  
O sistema envia dados ao **FIWARE** em núvem, que pode ser verificado com ferramentas como **Postman**

---

#  Objetivo Geral

A solução busca trazer **saúde e produtividade** para profissionais autônomos, monitorando:

- movimento corporal contínuo  
- início e fim de serviços  
- tempo total trabalhado  
- recomendação automática de pausas  

---

# 🔧 Funcionalidades da Pulseira

### ✔ Monitoramento de Movimento (MPU6050)
A pulseira calcula o nível médio de movimento a cada segundo e envia o valor ao MQTT e recomenda pausas a cada 45 minutos seguidos de trabalho.

### ✔ Registro de Trabalho via Botões
- **Botão 1 (b1)** → início  
- **Botão 2 (b2)** → fim  

### ✔ LEDs Indicadores (3 LEDs separados)
O estado atual do profissional é comunicado instantaneamente através de 3 LEDs físicos, seguindo esta lógica:

- LED Verde → IN_PROGRESS (Trabalho em progresso)

- LED Vermelho → FINISHED (Serviço finalizado)

- LED Azul → PAUSED (Trabalho em pausa)

- LED Amarelo (Vermelho + Verde) → RECOMMEND_PAUSE (Alerta de pausa por tempo excessivo)

- (LEDs Apagados) → IDLE (Ocioso, aguardando início)

# 🏗 Arquitetura Geral

A arquitetura é baseada em componentes FIWARE:

1. **ESP32**: coleta e envia dados via MQTT.
2. **IoT Agent MQTT**: recebe dados do ESP32 e os traduz para o Orion.
3. **Orion Context Broker**: gerencia o contexto em tempo real.
4. **STH-Comet**: armazena o histórico dos atributos para consultas.

![Arquitetura da Solução](link)
[👉 Clique aqui para baixar o diagrama](link)

---

## 🔌 Diagrama de Ligação (Hardware)
Componentes e conexões principais:

| Componente            | Pino ESP32 |
| --------------------- | ---------- |
| **Botão Start (b1)**  | 13         |
| **Botão Stop (b2)**   | 12         |
| **LED Vermelho**      | 14         |
| **LED Verde**         | 27         |
| **LED Azul**          | 26         |
| **MPU6050 - SDA**     | 21         |
| **MPU6050 - SCL**     | 22         |
| **VCC sensores/LEDs** | 3V3        |
| **GND geral**         | GND        |

> **Resistores de 220 Ω** em série com cada LED. 

---

## Simulação do Código
Simule esse projeto em https://wokwi.com/projects/447704037603329025

---

#  Colaboradores

- **Kaue Soares Madarazzo**
- **Nicolas Mendes dos Santos**

## Agradecimentos

- Professor Fabio Cabrini (Disciplina: Edge Computing and Computer Systems, FIAP)