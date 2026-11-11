# Protocolo TeleJSON

**Copyright (c) 2026 Cauan Abraão Rodrigues de Azevedo - LASER-UFRPE**

TeleJSON usa NDJSON: cada linha contém um objeto JSON completo terminado por `\n`.
`v` inicia em 1. Mudanças incompatíveis incrementam a versão; campos novos são aditivos
e consumidores devem ignorar campos desconhecidos.

## Cabeçalho

| Campo | Tipo | Descrição |
|---|---|---|
| `v` | inteiro | Versão do protocolo |
| `mod` | string | Identificador do módulo |
| `seq` | uint32 | Sequência por módulo, incluindo mensagens descartadas |
| `ts` | uint32 | `millis()` desde o boot |

O modo `data` usa `data` e os helpers usam `type: tlm` ou `type: evt`. Eventos
também possuem `level` e `code`. O modo `flat` mescla os campos do corpo na raiz.
Chaves reservadas encontradas no corpo são renomeadas para `_user_<chave>` e
contabilizadas em `reservedRenamed`.

Falhas usam eventos com `level: error` e `data` contendo `message`, `operation`,
`details` (quando disponível) e `recoverable`. Se Telnet estiver indisponível,
o diagnóstico é emitido no Serial Monitor; a entrega ao host não pode ser garantida
quando o único canal está indisponível.
