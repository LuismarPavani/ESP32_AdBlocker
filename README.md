# 🛡️ Bloqueador de Anúncios ESP32

🇧🇷 Português · [🇺🇸 English](README.en.md)

Bloqueador de anúncios por **DNS** para toda a rede com **ESP32-S3**, no estilo do Pi-hole, com **página web** servida pela própria placa, **gráfico de 24 h**, **rankings**, informações do ESP e **OTA**.

![Plataforma](https://img.shields.io/badge/plataforma-ESP32--S3-blue)
![IDE](https://img.shields.io/badge/IDE-Arduino-00979D)
![Core](https://img.shields.io/badge/arduino--esp32-3.3.12-success)
![Licença](https://img.shields.io/badge/licen%C3%A7a-AGPL--3.0-lightgrey)

> Projeto baseado no **ESP32_AdBlocker** original, traduzido para português e ampliado.

<!--
![PC](docs/img/inicio.png)
![ESP Info](docs/img/esp-info.png)
-->

---

## 📑 Sumário

1. [Recursos](#-recursos)
2. [Como funciona](#-como-funciona)
3. [Página web local](#-página-web-local)
4. [Hardware](#-hardware)
5. [Instalação do software](#-instalação-do-software)
6. [Primeira configuração](#-primeira-configuração)
7. [Endpoints locais](#-endpoints-locais)
8. [Segurança](#-segurança)
9. [Solução de problemas](#-solução-de-problemas)
10. [Estrutura do repositório](#-estrutura-do-repositório)
11. [Ideias futuras](#-ideias-futuras)
12. [Créditos e licença](#-créditos-e-licença)

---

## ✨ Recursos

**Bloqueio e DNS**
- Bloqueio por DNS para toda a rede, incluindo subdomínios.
- Até três listas combinadas, bloqueio e desbloqueio manual e pausa temporizada.
- Cache de respostas e servidor DNS reserva.

**Interface e manutenção**
- Interface traduzida para português.
- **Tela inicial nova:** anel com o percentual bloqueado (verde, amarelo ou vermelho), pausa e liga/desliga no topo, cartões de resumo, barras de Wi-Fi e temperatura do chip.
- **Gráfico das últimas 24 h** de consultas permitidas e bloqueadas, em blocos de 10 minutos.
- **Mais bloqueados** (contagem aproximada) e **aparelhos que mais consultam**.
- **Aba ESP Info:** chip, temperatura, RAM, PSRAM, flash, LittleFS, Wi-Fi, tempo ligado e motivo do último reinício.
- Atualização do firmware pelo navegador (OTA).
- **Histórico do gráfico salvo na flash** a cada hora e antes de reinícios controlados.
- **Contador de reinícios** por motivo e **backup/restauração** das configurações (aba ESP Info).
- Acesso pelo nome na rede: `http://NOME.local` (o *hostName* das configurações).

O gráfico é salvo na flash; os rankings **zeram quando a placa reinicia**.

---

## 🧭 Como funciona

```mermaid
flowchart LR
  APP["Aparelhos da rede"] -->|"DNS :53"| ESP["ESP32-S3<br/>AdBlocker"]
  ESP -->|"0.0.0.0 se bloqueado"| APP
  ESP -->|"se permitido"| DNS["DNS externo"]
  NAV["Web"] -->|"HTTP :80"| ESP
  ESP -->|HTTPS| LISTA["Blocklist"]
```

| Tarefa | Intervalo |
|---|---|
| Download da lista | 1 vez por dia |
| Sinal e temperatura na tela | a cada 5 s |
| Gráfico e rankings na tela | a cada 10 s |
| Bloco do gráfico | 10 min (144 blocos = 24 h) |

---

## 🌐 Página web local

| Aba | Conteúdo |
|---|---|
| **AdBlocker** | percentual bloqueado, pausa, resumo, gráfico, rankings e lista |
| **Registro** | log ao vivo e informações do sistema |
| **Config.** | rede, listas, senha e demais ajustes |
| **ESP Info** | chip, memória, armazenamento, Wi-Fi e saúde |
| **OTA** | envio de um novo firmware |

- **Verificar / Bloquear / Desbloquear** um domínio: seção **Lista de bloqueio e domínios**.
- **Listas:** a padrão é a [StevenBlack](https://github.com/StevenBlack/hosts). É possível somar até duas listas extras em **Config. > Settings**; são aceitos os formatos hosts, adblock, lista de domínios e `*.dominio`.
- **Pausar:** 5 min, 30 min ou 2 h. Leva cerca de um minuto para valer.
- Anúncios servidos pelo mesmo servidor do conteúdo (como os do YouTube) não são bloqueados por DNS.

---

## 🔩 Hardware

- Placa ESP32 **com PSRAM**. Testado em um ESP32-S3 N16R8 (16 MB de flash, 8 MB de PSRAM).
- Arduino IDE com o pacote **esp32 da Espressif** (usado: 3.3.12).
- Nenhuma biblioteca extra: o projeto usa apenas as que vêm no pacote esp32.
- Cabo USB de dados de boa qualidade e fonte de 5 V estável (1 A ou mais).

Não há ligações: basta a placa e a alimentação por USB.

---

## 💻 Instalação do software

### Preparar o Arduino IDE

1. Em **Arquivo > Preferências**, no campo **URLs adicionais de gerenciadores de placas**, adicione:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Em **Ferramentas > Placa > Gerenciador de placas**, procure `esp32` e instale o pacote da **Espressif Systems**.
3. Abra `ESP32_AdBlocker.ino`. A pasta precisa se chamar `ESP32_AdBlocker` (sem `-main`).

### Configurar a placa (ESP32-S3 N16R8)

No menu **Ferramentas**:

| Opção | Valor |
|---|---|
| Placa | ESP32S3 Dev Module |
| Porta | a porta da sua placa (ex.: COM8) |
| USB CDC On Boot | Disabled |
| CPU Frequency | 240MHz (WiFi) |
| Core Debug Level | None |
| USB DFU On Boot | Disabled |
| Erase All Flash Before Sketch Upload | Disabled |
| Events Run On | Core 1 |
| Flash Mode | QIO 80MHz |
| Flash Size | **16MB (128Mb)** |
| JTAG Adapter | Disabled |
| Arduino Runs On | Core 1 |
| USB Firmware MSC On Boot | Disabled |
| Partition Scheme | **8M with spiffs (3MB APP/1.5MB SPIFFS)** |
| PSRAM | **OPI PSRAM** |
| Upload Mode | UART0 / Hardware CDC |
| Upload Speed | 115200 |
| USB Mode | Hardware CDC and JTAG |
| Zigbee Mode | Disabled |

### Partição de 16 MB

O arquivo `partitions.csv` na pasta do sketch aumenta o LittleFS de 1,5 MB para 9,5 MB. O Arduino o usa automaticamente, mesmo com "8M with spiffs" selecionado. Se ele não existir, copie `extras/partitions_16MB.csv` e renomeie para `partitions.csv`.

- Só vale para placas com **16 MB** de flash. Em placas menores, apague o arquivo.
- A tabela só é trocada com gravação pela **USB**, não por OTA.
- O tamanho máximo do programa mostrado na compilação não muda.

### Gravar

**Primeira vez (USB):** clique em **Carregar**. Abra o Monitor Serial em **115200** para acompanhar.

**Atualizações (OTA):** use **Sketch > Exportar binário compilado** e envie o arquivo `ESP32_AdBlocker.ino.bin` pela aba **OTA**. Não use o `merged.bin`, `bootloader.bin` ou `partitions.bin`. Depois, atualize a página com **Ctrl+F5**.

---

## 🚀 Primeira configuração

1. Conecte no hotspot **ESP32_AdBlocker_...** e abra `http://192.168.4.1`.
2. Escolha a sua rede Wi-Fi (2,4 GHz), informe a senha e salve.
3. Veja no Monitor Serial o IP recebido e abra-o no navegador.
4. Em **Config. > Network**, defina um IP fixo, o IP do roteador, uma senha para a página e uma senha do hotspot (8+ caracteres).
5. Aguarde o download da lista de bloqueio.
6. No roteador (ou em cada aparelho), use o IP do ESP32 como **servidor DNS**.
7. Desative o **DNS seguro** no navegador e, se necessário, o DNS IPv6. Caso contrário, o bloqueio é ignorado.

Para testar só em um PC com Windows (Prompt como administrador):

```
netsh interface ip set dns "Wi-Fi" static IP_DO_ESP32
netsh interface ip set dns "Wi-Fi" dhcp
```

O segundo comando desfaz a alteração.

---

## 🔗 Endpoints locais

| Rota | Função |
|---|---|
| `/` | página principal |
| `/espinfo` | dados da placa (JSON) |
| `/stats` | histórico e rankings (JSON) |
| `/control?pauseMin=5` | pausa o bloqueio |

Para consultar por script: `curl -H "X-AdBlocker: 1" http://IP_DO_ESP32/espinfo` (com senha, acrescente `-u usuario:senha`).

---

## 🔒 Segurança

- Defina a **senha da página** em Config. > Network. Sem ela, qualquer aparelho da rede pode mudar ajustes ou enviar firmware.
- Pedidos que leem dados ou mudam algo exigem o cabeçalho `X-AdBlocker`, o que impede outros sites de acessar a placa pelo seu navegador.
- Não exponha a placa à internet (sem redirecionamento de portas).

---

## 🔧 Solução de problemas

| Sintoma | O que fazer |
|---|---|
| Reinicia sozinho, `brownout` | Problema de energia: troque o cabo, a porta USB ou a fonte |
| `Crash loop detected` | Corrija a causa (veja o serial); o modo de segurança tenta voltar após 10 minutos |
| LittleFS continua com 1,5 MB | Confira o nome `partitions.csv` e grave pela USB |
| Página antiga após OTA | Aperte **Ctrl+F5** |
| `403 Request blocked` em `/espinfo` ou `/stats` | Normal ao abrir direto no navegador: falta o cabeçalho `X-AdBlocker` |
| Só o IP do roteador aparece nos aparelhos | O roteador repassa as consultas; configure o DNS via DHCP, se ele permitir |

---

## 📁 Estrutura do repositório

```
ESP32_AdBlocker/
├── ESP32_AdBlocker.ino   inicialização
├── appSpecific.cpp       bloqueio e listas
├── externalDNS.cpp       servidor DNS
├── stats.cpp             gráfico e rankings
├── webServer.cpp         servidor web
├── webPages.h            página embutida (gerado)
├── partitions.csv        partição de 16 MB
├── data/                 fontes da página
└── extras/               scripts e originais
```

Altere `data/AdBlocker.htm` ou `data/common.js`, rode `python extras/embed_web.py` (ou `extras\embed_web.ps1`) para regenerar o `webPages.h` e compile.

---

## 💡 Ideias futuras

- Guardar a lista como hash para caber mais domínios.

---

## 🙏 Créditos e licença

Baseado no projeto ESP32_AdBlocker original e nas contribuições de @PoloB12, @mrcodetastic, @dateno1, @blueheart001 e @chihafuyu. A documentação técnica completa (desempenho, DNS, segurança, Ethernet e LED) está no [README original](extras/original_en/README_original.md).

Este projeto é distribuído sob a licença **GNU AGPL v3** (arquivo [LICENSE](LICENSE)). Ao redistribuir ou disponibilizar uma versão modificada em rede, mantenha os créditos e publique o código-fonte.

Modificações: Luismar Pavani (2026).
