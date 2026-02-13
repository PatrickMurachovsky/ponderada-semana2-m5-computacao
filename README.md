# Implementação de DHT em C++ com Casos de Teste (Chord Simplificado)

## Conceito de DHT
Uma **Distributed Hash Table (DHT)** é uma estrutura distribuída em que múltiplos nós cooperam para armazenar e localizar pares **(chave, valor)**.  
A ideia principal é que cada chave é transformada em um identificador numérico por uma função de **hash**, e então a responsabilidade de armazenamento dessa chave é atribuída a um nó específico do sistema.

Nesta implementação, a DHT é inspirada no **Chord**, usando um **anel lógico** (circular) de identificadores.

---

## Descrição da Implementação
Este projeto implementa uma DHT em C++ em uma **simulação local (sem rede)**.

### Regras de funcionamento
- Espaço de IDs (anel): `0..(2^m - 1)`
- Cada nó possui um `nodeId` dentro desse intervalo
- Cada chave `key` vira um `keyId = hash(key) % ringSize`
- O nó responsável por `keyId` é o **sucessor no sentido horário**:
  - o primeiro nó com `nodeId >= keyId`
  - se não existir, ocorre **wrap-around** e o sucessor vira o primeiro nó do anel

### Funcionalidades implementadas
- `addNode(nodeId)` → entrada de nó no anel (**JOIN**) + redistribuição de chaves
- `removeNode(nodeId)` → saída de nó (**LEAVE**) + transferência de chaves ao sucessor
- `put(key, value)` → inserção/atualização
- `get(key)` → consulta
- `del(key)` → remoção
- `ownerOf(key)` → retorna qual nó é responsável pela chave (apoio para testes)

---

## Como executar

### Compilar e rodar (Replit / Linux / Mac / WSL)
```bash
g++ -std=c++17 -O2 -Wall main.cpp -o dht
./dht
