# Cortina IoT com ESP32

O ESP32 controla a cortina pelo driver A4988, pelos botões locais e pelo Home Assistant via MQTT.

## Problema

Ajustar uma cortina manual exige que o usuário vá até a janela sempre que quiser mudar a iluminação ou a privacidade do ambiente. A cortina automatizada permite abrir e fechar pelo Home Assistant ou pelos botões locais. Também pode reagir a mudanças de luminosidade conforme o modo selecionado.

## Equipamentos e funções

| Equipamento | Função no projeto |
| --- | --- |
| ESP32 | Executa o firmware, lê os sensores e botões, controla o motor e se comunica com o Home Assistant via Wi-Fi e MQTT. |
| Driver A4988 | Recebe os sinais de passo e direção do ESP32 e aciona o motor. |
| Motor de passo | Movimenta a cortina para abrir ou fechar. |
| Sensor PIR | Detecta movimento no ambiente e pode acionar a abertura automática. |
| Módulo LDR | Mede a luminosidade relativa para automatizar a abertura e o fechamento conforme o modo selecionado. |
| Sensor ultrassônico HC-SR04 | Mede a distância até um objeto no caminho da cortina. O firmware usa essa leitura para bloquear ou interromper o fechamento. |
| Botões Abrir, Fechar e Salvar | Abrir e Fechar comandam a cortina localmente. No modo de aprendizado, esses dois botões movimentam o motor e Salvar registra os limites do curso. |
| Botões Luz e Tamanho | Luz alterna os modos de automação por luminosidade. Tamanho seleciona o curso simulado da cortina. |

## Software e organização do código

O firmware do ESP32 foi escrito em C++ com o framework Arduino e é compilado com o PlatformIO. O circuito pode ser simulado no Wokwi com o arquivo [`diagram.json`](diagram.json).

| Arquivo ou módulo | Responsabilidade |
| --- | --- |
| [`src/main.cpp`](src/main.cpp) | Coordena os comandos locais e remotos, as regras de automação e a interrupção do fechamento ao detectar um obstáculo. |
| [`src/hardware/`](src/hardware/) | Lê os botões, o PIR, o LDR e o HC-SR04. Usa a biblioteca AccelStepper para controlar o motor de passo pelo A4988. |
| [`src/logica/`](src/logica/) | Gerencia a calibração do curso e grava os limites de abertura e fechamento na memória do ESP32. |
| [`src/rede/comunicacao.cpp`](src/rede/comunicacao.cpp) | Conecta o ESP32 ao Wi-Fi e usa a biblioteca ArduinoHA para receber comandos e publicar o estado da cortina e as leituras dos sensores via MQTT. |
| [`include/config.h`](include/config.h) | Define os pinos, os parâmetros de movimento, os limiares dos sensores e a configuração de rede. |

### Home Assistant na máquina virtual

No ambiente usado neste projeto, o Home Assistant roda em uma máquina virtual e oferece a interface de controle e monitoramento da cortina. O ESP32 e o Home Assistant trocam mensagens por meio de um broker MQTT acessível a ambos. O endereço definido em `include/config.h` deve apontar para o broker usado nessa instalação.

## Curso padrão e calibração opcional

Na primeira execução, o firmware usa 0 passos para a posição fechada e 200 passos para a aberta. Ao ligar ou reiniciar, o firmware assume que a cortina está fechada e aceita comandos imediatamente.

O curso de 200 passos é ilustrativo. Umum curso válido gravada na memória tem prioridade sobre o padrão. Em um mecanismo real, calibre o curso antes de usar o movimento automático.

### Calibração manual

1. Segure o botão 1 por dois segundos para entrar no modo de aprendizado.
2. Use o botão 1 para abrir e o botão 2 para fechar. Solte o botão de direção no ponto de abertura desejado e pressione Salvar.
3. Mova a cortina até a posição fechada, solte o botão de direção e pressione Salvar novamente.

O firmware grava os dois limites juntos, no segundo salvamento. O curso deve ser positivo e de até 10.000 passos. Após salvar, o modo normal volta automaticamente. Um toque curto no botão 1 abre a cortina e um toque no botão 2 fecha.

## Sensores e botões adicionais

| Componente | Sinal no ESP32 | Função |
| --- | --- | --- |
| PIR | OUT no GPIO 27 | Abre a cortina ao detectar um novo movimento e publica o estado no Home Assistant. |
| Módulo LDR | AO no GPIO 34 e alimentação em 3,3 V | Mede a luminosidade relativa e detecta mudanças entre claro e escuro. |
| Botão Luz | GPIO 25 e GND | Alterna entre Desligado, Ao amanhecer e Ao escurecer. |
| Botão Tamanho | GPIO 26 e GND | Alterna entre 1 m (200 passos), 2 m (400 passos) e 3 m (600 passos). |

No modo **Ao amanhecer**, a cortina abre quando clareia e fecha quando escurece. O modo **Ao escurecer** inverte essas ações. O firmware confirma escuro em até 35% e claro a partir de 65%, depois de 400 ms em cada faixa. A primeira leitura estável serve de referência e não dispara a abertura. A automação só move a cortina com um curso válido, o modo de aprendizado desligado e o motor parado.

O percentual do LDR representa a leitura relativa do conversor analógico, com valor maior sob mais luz. Ajuste os limiares em `include/config.h` conforme o ambiente e instale o sensor onde a própria cortina não faça sombra sobre ele. No Wokwi, deixe o LDR em 0,1 lux por pelo menos um segundo e depois em 500 lux por pelo menos um segundo para simular o amanhecer. Inverta a ordem para simular o escurecimento. Para testar o PIR, selecione o sensor e simule movimento com a cortina fechada e o motor parado. As mensagens com os prefixos `[LDR]` e `[PIR]` aparecem no monitor serial.

O botão Tamanho exibe a seleção no monitor serial e no Home Assistant. Cada tamanho seleciona um curso ilustrativo, contado a partir do limite fechado. Trocar de tamanho exige que o motor esteja parado e fora do modo de aprendizado. O novo curso passa a valer no próximo comando. Uma calibração manual salva vale ao concluir a gravação e ao reiniciar. O modo de luz volta a Ao amanhecer e o seletor começa em 1 m ao reiniciar.

No Home Assistant, o dispositivo **ESP32 Cortina** oferece os botões **Selecionar 1 m**, **Selecionar 2 m** e **Selecionar 3 m** para escolher diretamente o curso. O sensor de tamanho exibe a seleção.

## Teste de obstáculo com HC-SR04

O sensor ultrassônico usa TRIG no GPIO 32 e ECHO no GPIO 33. No Wokwi, selecione o HC-SR04 e ajuste a distância. O Home Assistant recebe a última distância válida, em centímetros, e o estado do sensor **Obstáculo no caminho**.

1. Com a cortina aberta, ajuste a distância para 10 cm e tente fechar. O serial deve indicar que o fechamento foi bloqueado.
2. Ajuste a distância para 100 cm e mande fechar novamente. Durante o movimento, volte para 10 cm para testar a parada.
3. Remova o obstáculo e dê um novo comando de fechamento.

O limite de 20 cm pode ser ajustado em `include/config.h`. Leituras sem eco não bloqueiam o motor. O recurso é demonstrativo. Em uma montagem real, use um divisor de tensão ou conversor de nível no ECHO de 5 V antes de ligá-lo ao ESP32.

## Credenciais MQTT locais

Se o broker exigir autenticação, crie `include/mqtt_local.h` com as duas definições abaixo e preencha seus valores. O Git ignora esse arquivo. Ajuste também o endereço do broker em `include/config.h`.

```cpp
#pragma once
#define MQTT_USERNAME "seu_usuario"
#define MQTT_PASSWORD "sua_senha"
```
