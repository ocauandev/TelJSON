# Consumindo mensagens TeleJSON no host

**Copyright (c) 2026 Cauan Abraão Rodrigues de Azevedo - LASER-UFRPE**

Este documento descreve aplicações que rodam no **computador host**, não no
ESP32. A biblioteca TeleJSON instalada no ESP32 apenas publica as mensagens.
Crie uma pasta separada para seus consumidores, por exemplo:

```text
telejson-host/
├── host_monitor.py
└── dashboard/
    ├── index.html
    ├── app.js
    └── style.css
```

Não copie esses arquivos para `src/`, `lib/` ou para o firmware.

O TeleJSON envia objetos JSON no formato **NDJSON**: cada mensagem ocupa uma
linha completa e termina com `\n`. Para consumir os dados, conecte-se ao IP do
ESP32 na porta Telnet configurada, normalmente a porta `23`.

## Conectando manualmente

Linux/macOS:

```bash
nc 192.168.1.50 23
```

Windows PowerShell:

```powershell
Test-NetConnection 192.168.1.50 -Port 23
```

O `Test-NetConnection` apenas testa a porta. Para receber e interpretar as
mensagens, crie no host um programa como `host_monitor.py`.

## Criando o monitor no host

No computador host, crie `host_monitor.py` com este conteúdo:

```python
import argparse
import json
import socket
import time

def monitor(host, port, output):
    last_seq = None
    while True:
        try:
            with socket.create_connection((host, port), timeout=5) as connection:
                for line in connection.makefile("r", encoding="utf-8"):
                    message = json.loads(line)
                    if message.get("v") != 1:
                        print(f"{host}: versão desconhecida")
                        continue

                    for field in ("mod", "seq", "ts"):
                        if field not in message:
                            print(f"{host}: cabeçalho sem {field}")

                    sequence = message.get("seq")
                    if last_seq is not None and sequence != (last_seq + 1) & 0xFFFFFFFF:
                        print(f"{host}: lacuna {last_seq} -> {sequence}")
                    last_seq = sequence

                    print(json.dumps(message, ensure_ascii=False))
                    if output:
                        with open(output, "a", encoding="utf-8") as file:
                            file.write(json.dumps(message, ensure_ascii=False) + "\n")
        except (OSError, ValueError, json.JSONDecodeError) as error:
            print(f"{host}: {error}; reconectando")
            time.sleep(2)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("ips", nargs="+")
    parser.add_argument("--port", type=int, default=23)
    parser.add_argument("--jsonl")
    args = parser.parse_args()
    for host in args.ips:
        import threading
        threading.Thread(
            target=monitor, args=(host, args.port, args.jsonl), daemon=True
        ).start()
    while True:
        time.sleep(3600)

if __name__ == "__main__":
    main()
```

Execute no host:

```bash
python host_monitor.py 192.168.1.50
```

Para vários módulos:

```bash
python host_monitor.py 192.168.1.50 192.168.1.51 192.168.1.52
```

Salvar JSONL:

```bash
python host_monitor.py 192.168.1.50 --jsonl telemetry.jsonl
```

Esse programa usa apenas a biblioteca padrão do Python e:

- valida `v`, `mod`, `seq` e `ts`;
- detecta lacunas na sequência `seq`;
- reconecta automaticamente após desconexões;
- imprime as mensagens recebidas;
- pode salvar JSONL.

## Criando um dashboard web no host

O navegador não consegue abrir diretamente uma conexão Telnet TCP por
JavaScript. Portanto, o host precisa de um pequeno backend que faça a ponte
Telnet → HTTP/SSE. Esse backend deve conectar-se aos ESP32 e repassar cada
objeto JSON ao navegador.

Crie no host um backend, por exemplo `server.py`, usando a mesma lógica do
`host_monitor.py`, e exponha uma rota SSE `/events`. Uma implementação mínima
de envio SSE é:

```python
def send_sse(response, message):
    import json
    payload = json.dumps(message, ensure_ascii=False)
    response.write(f"data: {payload}\n\n".encode("utf-8"))
    response.flush()
```

Depois crie `dashboard/index.html`:

```html
<!doctype html>
<html lang="pt-BR">
<body>
  <h1>TeleJSON</h1>
  <div id="messages"></div>
  <script>
    const stream = new EventSource(
      "/events?ips=192.168.1.50,192.168.1.51&port=23"
    );
    stream.onmessage = (event) => {
      const message = JSON.parse(event.data);
      const body = message.data ?? message;
      const item = document.createElement("pre");
      item.textContent = JSON.stringify({mod: message.mod, body}, null, 2);
      document.querySelector("#messages").prepend(item);
    };
  </script>
</body>
</html>
```

Sirva essa pasta com seu backend ou com um servidor HTTP separado. O dashboard
deve rodar no computador host e apenas consumir a rota HTTP/SSE do backend.

### Criando seu próprio dashboard com JavaScript

Use o mesmo endpoint SSE e trate cada evento como um objeto JSON:

```javascript
const stream = new EventSource(
  "/events?ips=192.168.1.50,192.168.1.51&port=23"
);

stream.onmessage = (event) => {
  const message = JSON.parse(event.data);
  const body = message.data ?? message; // data ou modo flat

  if (message.type === "evt") {
    console.log(`[${message.level}] ${message.code}`, body);
    return;
  }

  // Atualize seus gráficos, cartões ou tabelas aqui.
  console.log(message.mod, body);
};
```

Para produção, valide `v`, `mod`, `seq` e `ts`, mantenha o último `seq` por
módulo e trate `stream.onerror` para indicar perda de conexão na interface.

## Estrutura da mensagem

Mensagem de telemetria no modo `data`:

```json
{
  "v": 1,
  "mod": "mod1",
  "seq": 120,
  "ts": 53210,
  "type": "tlm",
  "data": {
    "temp": 24.5,
    "heap": 182340
  }
}
```

Evento:

```json
{
  "v": 1,
  "mod": "mod2",
  "seq": 45,
  "ts": 53890,
  "type": "evt",
  "level": "error",
  "code": "SENSOR_TIMEOUT",
  "data": {
    "sensor": "imu"
  }
}
```

No modo `flat`, os campos do corpo ficam diretamente na raiz:

```json
{
  "v": 1,
  "mod": "mod1",
  "seq": 121,
  "ts": 53310,
  "temp": 24.5,
  "batt": {
    "v": 3.91,
    "pct": 82
  }
}
```

## Campos do cabeçalho

| Campo | Tipo | Uso |
|---|---|---|
| `v` | inteiro | Versão do protocolo. Atualmente `1`. |
| `mod` | string | Identificador do ESP32. |
| `seq` | uint32 | Sequência crescente por módulo. |
| `ts` | uint32 | Milissegundos desde o boot do ESP32. |

O consumidor deve ignorar campos desconhecidos. Uma mudança incompatível
incrementará `v`.

## Detectando perda de mensagens

Mantenha o último `seq` recebido separadamente para cada `mod`. O próximo valor
esperado é:

```text
esperado = (ultimo_seq + 1) módulo 2^32
```

Se o valor recebido for diferente, houve uma lacuna. Isso pode ocorrer por
fila cheia, mensagem maior que o buffer, reinicialização do módulo ou perda de
conexão. Depois de uma reinicialização, `seq` pode começar novamente em zero;
use `ts` e o comportamento do módulo para distinguir esse caso.

## Exemplo em Python

O exemplo abaixo conecta-se a um módulo, valida o cabeçalho e identifica lacunas:

```python
import json
import socket

HOST = "192.168.1.50"
PORT = 23
last_seq = None

with socket.create_connection((HOST, PORT), timeout=5) as connection:
    stream = connection.makefile("r", encoding="utf-8")

    for line in stream:
        message = json.loads(line)

        if message.get("v") != 1:
            print("Versão de protocolo desconhecida")
            continue

        required = ("mod", "seq", "ts")
        missing = [field for field in required if field not in message]
        if missing:
            print(f"Cabeçalho inválido; faltando: {missing}")
            continue

        sequence = message["seq"]
        if last_seq is not None:
            expected = (last_seq + 1) & 0xFFFFFFFF
            if sequence != expected:
                print(f"Lacuna em {message['mod']}: {last_seq} -> {sequence}")
        last_seq = sequence

        if message.get("type") == "evt":
            print(
                f"[{message['level']}] {message['code']}: "
                f"{message.get('data', {})}"
            )
        else:
            print(message.get("data", message))
```

## Consumindo vários módulos

Cada ESP32 possui seu próprio `mod`, `seq` e conexão Telnet. O host deve manter
um estado independente por módulo:

```python
last_seq_by_module = {}

module = message["mod"]
previous = last_seq_by_module.get(module)
if previous is not None:
    expected = (previous + 1) & 0xFFFFFFFF
    if message["seq"] != expected:
        print(f"Lacuna no módulo {module}")
last_seq_by_module[module] = message["seq"]
```

Não combine sequências de módulos diferentes.

## Consumindo eventos de erro

Erros são eventos com `type: "evt"` e `level: "error"`. O corpo normalmente
contém:

| Campo | Descrição |
|---|---|
| `code` | Código estável para classificação automática. |
| `data.message` | Descrição legível da falha. |
| `data.operation` | Operação que falhou. |
| `data.details` | Detalhes adicionais, quando disponíveis. |
| `data.recoverable` | Indica se a biblioteca pode tentar continuar. |

Se Wi-Fi, Telnet ou a fila estiverem indisponíveis, o host não poderá receber
esse evento pelo canal Telnet. Nesse caso, o diagnóstico é enviado ao Serial
Monitor do ESP32 e ficará indisponível para o host até que a conectividade seja
restabelecida, quando aplicável.

## Boas práticas para dashboards

1. Valide `v` e os campos do cabeçalho antes de usar o corpo.
2. Separe os dados por `mod`.
3. Use `seq` para detectar perda.
4. Use `ts` para ordenar mensagens dentro de um módulo.
5. Trate `type: "evt"` separadamente da telemetria.
6. Ignore campos desconhecidos para preservar compatibilidade futura.
7. Não envie comandos ao ESP32: a biblioteca é somente de transmissão
