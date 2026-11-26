# Manual de uso TeleJSON

**Copyright (c) 2026 Cauan Abraão Rodrigues de Azevedo - LASER-UFRPE**

## 1. Visão geral

TeleJSON é uma biblioteca C++ para ESP32 que publica telemetria e eventos em
JSON versionado, usando NDJSON sobre um único servidor Telnet.

Cada ESP32 executa uma instância independente. O computador host conecta-se ao
IP de cada módulo e agrega ou visualiza as mensagens.

```mermaid
flowchart LR
  H[Aplicação no host] -->|Telnet| A[ESP32 módulo A]
  H -->|Telnet| B[ESP32 módulo B]
  H -->|Telnet| C[ESP32 módulo C]
```

A biblioteca é exclusivamente de envio. Ela não interpreta comandos.

## 2. Requisitos

- ESP32 clássico; compatibilidade com S3/C3 quando suportada pelo core.
- Arduino framework.
- Arduino-ESP32 2.0.17 como baseline; compilação validada também no core 3.2.0.
- ArduinoJson 7.
- PlatformIO ou Arduino IDE.
- Rede Wi-Fi com IP fixo disponível para cada módulo.

## 3. Instalação

### PlatformIO

Poderá declará-la assim:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps =
    https://github.com/ocauandev/TelJSON.git/TeleJSON@^0.1.0
```



### Arduino IDE

Instale a pasta da biblioteca e instale a dependência **ArduinoJson 7** pelo
Library Manager. Inclua:

```cpp
#include <TeleJSON.h>
```

## 4. Primeiro programa

```cpp
#include <TeleJSON.h>

using namespace telejson;

TeleJSON telemetry;

bool buildTelemetry(JsonObject body, void*) {
  body["temperature"] = 24.5;
  body["heap"] = ESP.getFreeHeap();
  return true;
}

void setup() {
  Serial.begin(115200);

  TeleConfig config;
  config.moduleId = "mod1";
  config.ssid = "MINHA_REDE";
  config.password = "MINHA_SENHA";
  config.ip = IPAddress(192, 168, 1, 50);
  config.gateway = IPAddress(192, 168, 1, 1);
  config.subnet = IPAddress(255, 255, 255, 0);
  config.dns = config.gateway;
  config.telnetPort = 23;
  config.maxClients = 2;
  config.queueSize = 4;
  config.jsonCapacity = 1024;
  config.bodyMode = BodyMode::Data;

  if (!telemetry.begin(config)) {
    Serial.println("Falha ao iniciar TeleJSON");
    return;
  }

  telemetry.everyMs(1000, buildTelemetry);
}

void loop() {
  telemetry.loop();
}
```

`telemetry.loop()` deve ser chamado frequentemente.

### Campos obrigatórios e opcionais

Nem todas as linhas do exemplo precisam ser escritas. `TeleConfig` possui
valores padrão, mas Wi-Fi e rede fixa precisam ser configurados corretamente.

| Linha/campo | Obrigatório? | Padrão | Explicação |
|---|---:|---|---|
| `Serial.begin(115200)` | Não para transmitir | — | Recomendado para visualizar erros no Serial Monitor. Não pertence ao `TeleConfig`. |
| `moduleId` | Sim | `"module"` | Nome do ESP32. Use um identificador único. |
| `ssid` | Sim | Nenhum | Nome da rede Wi-Fi. Sem ele, `begin()` falha. |
| `password` | Não | Rede aberta | Pode ser vazio ou `nullptr` somente em rede sem senha. |
| `ip` | Sim na rede fixa | `0.0.0.0` | IP exclusivo reservado para este ESP32. |
| `gateway` | Sim na rede fixa | `0.0.0.0` | Normalmente o IP do roteador. |
| `subnet` | Sim na rede fixa | `0.0.0.0` | Normalmente `255.255.255.0`. |
| `dns` | Recomendado | `0.0.0.0` | Pode ser o gateway, `8.8.8.8` ou o DNS da rede. |
| `telnetPort` | Não | `23` | Porta do servidor Telnet. |
| `maxClients` | Não | `2` | Clientes simultâneos; permitido de 1 a 4. |
| `queueSize` | Não | `4` | Mensagens aguardando envio; usa RAM. |
| `jsonCapacity` | Não | `1024` | Limite de bytes do JSON serializado. |
| `bodyMode` | Não | `BodyMode::Data` | Use `BodyMode::Flat` para campos na raiz. |

O mínimo recomendado é:

```cpp
TeleConfig config;
config.moduleId = "mod1";
config.ssid = "MINHA_REDE";
config.password = "MINHA_SENHA";
config.ip = IPAddress(192, 168, 1, 50);
config.gateway = IPAddress(192, 168, 1, 1);
config.subnet = IPAddress(255, 255, 255, 0);
config.dns = config.gateway;
```

As demais propriedades podem permanecer nos valores padrão.

### Onde encontrar os valores de rede

- **IP fixo:** escolha um endereço livre na mesma rede do roteador. Consulte
  os clientes DHCP do roteador e reserve um IP, por exemplo `192.168.1.50`.
- **Gateway:** geralmente é o endereço do roteador, como `192.168.1.1`.
- **Subnet:** em redes domésticas normalmente é `255.255.255.0`.
- **DNS:** use o gateway, `8.8.8.8` ou `1.1.1.1`.
- **Windows:** execute `ipconfig`.
- **Linux:** execute `ip address` e `ip route`.
- **macOS:** execute `ifconfig` e `route -n get default`.

O IP definido no firmware deve ser único e não pode estar sendo usado por outro
ESP32 ou dispositivo da rede.

## 5. Configuração

| Campo | Descrição |
|---|---|
| `moduleId` | Identificador do módulo no JSON. |
| `ssid` / `password` | Credenciais Wi-Fi. |
| `ip` | IP fixo do ESP32. |
| `gateway` | Gateway da rede. |
| `subnet` | Máscara da rede. |
| `dns` | Servidor DNS. |
| `telnetPort` | Porta Telnet; padrão `23`. |
| `maxClients` | Clientes simultâneos; padrão `2`, máximo `4`. |
| `queueSize` | Quantidade de mensagens na fila. |
| `jsonCapacity` | Limite de bytes serializados por mensagem. |
| `bodyMode` | `BodyMode::Data` ou `BodyMode::Flat`. |

Existe no máximo um servidor Telnet ativo por dispositivo. Uma segunda chamada
a `begin()` falha com segurança e gera diagnóstico.

## 6. Publicação de dados

### Callback

```cpp
bool buildData(JsonObject body, void*) {
  body["voltage"] = 3.91;
  body["battery"]["percent"] = 82;
  return true;
}

telemetry.publish(buildData);
```

### Telemetria periódica

```cpp
telemetry.everyMs(1000, buildData);
```

O callback deve retornar `true` quando o corpo foi construído corretamente.
Retornar `false` descarta a mensagem e gera um diagnóstico.

### Eventos

```cpp
bool buildEvent(JsonObject body, void*) {
  body["sensor"] = "imu";
  return true;
}

telemetry.publishEvent(
    EventLevel::Error,
    "SENSOR_TIMEOUT",
    buildEvent
);
```

Os níveis disponíveis são `Debug`, `Info`, `Warn`, `Error` e `Fatal`.

## 7. Formatos gerados

### Modo `data`

```json
{"v":1,"mod":"mod1","seq":120,"ts":53210,"type":"tlm","data":{"temp":24.5}}
```

Eventos adicionam `type`, `level` e `code`:

```json
{"v":1,"mod":"mod1","seq":121,"ts":53310,"type":"evt","level":"error","code":"SENSOR_TIMEOUT","data":{"sensor":"imu"}}
```

### Modo `flat`

```json
{"v":1,"mod":"mod1","seq":122,"ts":53410,"temp":24.5,"batt":{"pct":82}}
```

## 8. Protocolo

Cada linha é um objeto JSON completo terminado por `\n`.

| Campo | Tipo | Descrição |
|---|---|---|
| `v` | inteiro | Versão do protocolo; atualmente `1`. |
| `mod` | string | Identificador do módulo. |
| `seq` | `uint32` | Sequência por módulo. |
| `ts` | `uint32` | Milissegundos desde o boot. |

Campos desconhecidos devem ser ignorados pelos consumidores. Campos novos serão
aditivos; mudanças incompatíveis aumentarão a versão do protocolo.

As chaves `v`, `mod`, `seq` e `ts` são reservadas. Se aparecerem no corpo, a
biblioteca as renomeia para `_user_<chave>` e incrementa `reservedRenamed`.

## 9. Robustez e erros

A biblioteca:

- reconecta ao Wi-Fi com backoff exponencial sem bloquear;
- aceita e libera clientes sem bloquear;
- descarta bytes recebidos dos clientes;
- descarta a mensagem mais antiga quando a fila fica cheia;
- nunca trunca JSON;
- contabiliza mensagens descartadas, fila cheia e mensagens grandes;
- protege a fila para publicação concorrente entre tasks;
- não usa exceções C++.

Falhas são publicadas como eventos JSON com:

```json
{
  "type": "evt",
  "level": "error",
  "code": "JSON_TOO_LARGE",
  "data": {
    "message": "Descrição da falha",
    "operation": "publish",
    "details": "Detalhes adicionais",
    "recoverable": true
  }
}
```

Se o único canal Telnet estiver indisponível, o erro é enviado ao Serial
Monitor. Não é possível garantir que o host receba um erro quando a própria
rede está indisponível.

## 10. Diagnósticos

Os métodos abaixo são **getters de diagnóstico**. Eles apenas consultam o
estado da biblioteca; não enviam comandos ao ESP32 nem alteram a telemetria.

| Getter | Retorno | Significado |
|---|---|---|
| `messagesSent()` | `uint32_t` | Mensagens retiradas da fila e entregues com sucesso a pelo menos um cliente Telnet conectado. |
| `messagesDiscarded()` | `uint32_t` | Mensagens descartadas pela biblioteca, incluindo publicação antes de `begin()`, callback recusado, JSON grande ou rejeição da fila. |
| `queueDrops()` | `uint32_t` | Mensagens antigas removidas porque a fila estava cheia. Essa contagem também aparece como lacuna em `seq`. |
| `oversizeDrops()` | `uint32_t` | Tentativas rejeitadas por exceder o tamanho configurado para o buffer da fila. O JSON nunca é truncado. |
| `reservedRenamed()` | `uint32_t` | Quantidade de chaves reservadas (`v`, `mod`, `seq`, `ts`) renomeadas no corpo do usuário. |
| `connectedClients()` | `uint16_t` | Número atual de clientes Telnet conectados. O máximo configurado é 4. |
| `wifiConnected()` | `bool` | `true` quando o ESP32 está associado ao Wi-Fi; `false` durante queda ou reconexão. |
| `lastErrorCode()` | `const char*` | Código do último erro tratado pela biblioteca, como `JSON_TOO_LARGE`, `QUEUE_REJECTED` ou `CLIENT_LIMIT`. |

Exemplo de publicação periódica dos diagnósticos:

```cpp
bool buildDiagnostics(JsonObject body, void*) {
  body["sent"] = telemetry.messagesSent();
  body["discarded"] = telemetry.messagesDiscarded();
  body["queue_drops"] = telemetry.queueDrops();
  body["oversize_drops"] = telemetry.oversizeDrops();
  body["reserved_renamed"] = telemetry.reservedRenamed();
  body["clients"] = telemetry.connectedClients();
  body["wifi"] = telemetry.wifiConnected();
  body["last_error"] = telemetry.lastErrorCode();
  return true;
}

telemetry.everyMs(10000, buildDiagnostics);
```

Os contadores são acumulativos desde a inicialização e podem reiniciar após
reset do ESP32. `messagesSent()` conta a mensagem como entregue quando pelo
menos um cliente recebeu todos os bytes; a biblioteca não confirma que o host
processou o JSON.

`seq` pode apresentar lacunas quando mensagens foram descartadas. Consumidores
devem manter o último `seq` separadamente para cada `mod`:

```text
esperado = (ultimo_seq + 1) módulo 2^32
```

Após reboot, a sequência pode reiniciar; considere `ts` e o estado da conexão
ao interpretar a lacuna.

## 11. Criando consumidores no host

Monitor e dashboard não fazem parte do firmware. Crie uma pasta independente,
por exemplo:

```text
telejson-host/
├── host_monitor.py
└── dashboard/
    ├── index.html
    ├── app.js
    └── style.css
```

O arquivo `docs/consumindo.md` contém:

- um monitor Python usando apenas a biblioteca padrão;
- exemplos para um ou vários módulos;
- gravação em JSONL;
- estrutura de um dashboard web;
- exemplo de consumo com `EventSource`/SSE.

Não copie esses arquivos para `src/` ou `lib/` do firmware.

## 12. Exemplos

- `examples/BasicTelemetry`: telemetria periódica no modo `data`.
- `examples/CustomPayload`: corpo livre no modo `flat`.
- `examples/EventsAndTelemetry`: eventos e telemetria no mesmo módulo.


**Copyright (c) 2026 Cauan Abraão Rodrigues de Azevedo - LASER-UFRPE**
