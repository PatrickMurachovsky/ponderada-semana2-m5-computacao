#include <bits/stdc++.h>
using namespace std;

/*
  DHT (Distributed Hash Table) simulada localmente (sem rede),
  inspirada em Chord (versão simplificada, SEM finger table).

  Ideia:
  - Existe um "anel" de IDs de 0 até (2^m - 1).
  - Cada nó tem um ID dentro desse intervalo.
  - Cada chave (string) vira um keyId = hash(chave) % ringSize.
  - A chave é armazenada no nó responsável: o primeiro nó no sentido horário
    cujo nodeId >= keyId. Se passar do fim, volta para o começo (wrap-around).
*/

class DHT {
public:
    // Representa um nó da DHT
    struct Node {
        int id; // identificador do nó no anel
        unordered_map<string, string> kv; // armazenamento local: (chave -> valor)
    };

private:
    int m;                 // número de bits do anel
    int ringSize;          // tamanho do anel = 2^m
    map<int, Node> nodes;  // nós ativos ordenados pelo id (map mantém ordenado)

    // Converte uma chave string para um ID inteiro dentro do anel
    int keyToId(const string& key) const {
        size_t h = std::hash<string>{}(key);   // hash padrão do C++
        return (int)(h % ringSize);            // "encaixa" no intervalo do anel
    }

    // Encontra o nó sucessor (responsável) de um ID (keyId) no anel
    map<int, Node>::iterator findSuccessorById(int keyId) {
        if (nodes.empty()) return nodes.end();

        // lower_bound: primeiro nó com id >= keyId
        auto it = nodes.lower_bound(keyId);

        // Se não existir nó com id >= keyId, faz wrap para o primeiro nó
        if (it == nodes.end()) it = nodes.begin();
        return it;
    }

    // Retorna o predecessor (nó anterior no anel) de nodeId
    map<int, Node>::iterator predecessorOf(int nodeId) {
        if (nodes.empty()) return nodes.end();

        auto it = nodes.find(nodeId);
        if (it == nodes.end()) return nodes.end();

        // Se for o primeiro no map, o predecessor no anel é o último
        if (it == nodes.begin()) it = nodes.end();
        --it;
        return it;
    }

    /*
      Checa se x está no intervalo (a, b] no anel (wrap-around).
      - Se a < b: (a, b] normal
      - Se a > b: intervalo atravessa o fim do anel
      - Se a == b: intervalo cobre o anel inteiro
    */
    bool inIntervalOpenClosed(int x, int a, int b) const {
        if (a < b) return (x > a && x <= b);
        if (a > b) return (x > a || x <= b); // wrap-around
        return true; // a == b
    }

    /*
      Rebalanceamento após entrada de um nó:
      - Quando um novo nó entra, algumas chaves que estavam no sucessor
        passam a ser responsabilidade do novo nó.
      - Regra (Chord): novo nó pega chaves cujo keyId está em (pred, newNode].
    */
    void rebalanceAfterJoin(int newNodeId) {
        if (nodes.size() <= 1) return;

        auto itNew = nodes.find(newNodeId);

        // Sucessor do novo nó (próximo no sentido horário)
        auto itSucc = next(itNew);
        if (itSucc == nodes.end()) itSucc = nodes.begin(); // wrap

        // Predecessor do novo nó (anterior no anel)
        auto itPred = predecessorOf(newNodeId);

        int predId = itPred->first;
        int newId  = itNew->first;

        // Descobrir quais chaves do sucessor devem migrar
        vector<string> keysToMove;
        for (auto &p : itSucc->second.kv) {
            const string& key = p.first;
            int kid = keyToId(key);

            // Se está no intervalo (pred, newNode], agora pertence ao novo nó
            if (inIntervalOpenClosed(kid, predId, newId)) {
                keysToMove.push_back(key);
            }
        }

        // Mover de fato: copia pro novo nó e remove do sucessor
        for (auto &k : keysToMove) {
            itNew->second.kv[k] = itSucc->second.kv[k];
            itSucc->second.kv.erase(k);
        }
    }

public:
    // Construtor: define m e ringSize = 2^m
    explicit DHT(int mBits = 6) : m(mBits), ringSize(1 << mBits) {}

    bool empty() const { return nodes.empty(); }

    /*
      Entrada de nó (JOIN):
      - Valida ID no intervalo
      - Impede IDs duplicados
      - Insere no map (ordenado)
      - Rebalanceia as chaves que agora pertencem a este nó
    */
    bool addNode(int nodeId) {
        if (nodeId < 0 || nodeId >= ringSize) return false;
        if (nodes.count(nodeId)) return false;

        Node n;
        n.id = nodeId;
        nodes[nodeId] = std::move(n);

        rebalanceAfterJoin(nodeId);
        return true;
    }

    /*
      Saída de nó (LEAVE):
      - Transfere as chaves do nó removido para o sucessor (para não perder dados)
      - Remove o nó
    */
    bool removeNode(int nodeId) {
        auto it = nodes.find(nodeId);
        if (it == nodes.end()) return false;

        // Se houver mais de um nó, transfere dados para o sucessor
        if (nodes.size() > 1) {
            auto itSucc = next(it);
            if (itSucc == nodes.end()) itSucc = nodes.begin(); // wrap

            for (auto &p : it->second.kv) {
                itSucc->second.kv[p.first] = p.second;
            }
        }

        nodes.erase(it);
        return true;
    }

    /*
      PUT:
      - Calcula keyId
      - Encontra nó sucessor responsável
      - Armazena (key -> value) nesse nó
    */
    bool put(const string& key, const string& value) {
        if (nodes.empty()) return false;

        int kid = keyToId(key);
        auto it = findSuccessorById(kid);
        it->second.kv[key] = value;
        return true;
    }

    /*
      GET:
      - Calcula keyId
      - Vai no nó responsável
      - Busca a chave no map local do nó
      - Retorna optional (tem valor se encontrou, vazio se não)
    */
    optional<string> get(const string& key) {
        if (nodes.empty()) return nullopt;

        int kid = keyToId(key);
        auto it = findSuccessorById(kid);

        auto itKV = it->second.kv.find(key);
        if (itKV == it->second.kv.end()) return nullopt;

        return itKV->second;
    }

    /*
      DEL:
      - Calcula keyId
      - Encontra nó responsável
      - Remove a chave, se existir
    */
    bool del(const string& key) {
        if (nodes.empty()) return false;

        int kid = keyToId(key);
        auto it = findSuccessorById(kid);
        return it->second.kv.erase(key) > 0;
    }

    // Auxiliar para testes: retorna qual nó é responsável por uma chave
    int ownerOf(const string& key) {
        if (nodes.empty()) return -1;
        int kid = keyToId(key);
        auto it = findSuccessorById(kid);
        return it->first;
    }
};

// ------------------- Mini "framework" de testes -------------------
static int passed = 0, failed = 0;

void assertTrue(bool cond, const string& msg) {
    if (cond) passed++;
    else {
        failed++;
        cerr << "[FAIL] " << msg << "\n";
    }
}

void assertEq(const string& got, const string& expected, const string& msg) {
    assertTrue(got == expected, msg + " (got=" + got + ", expected=" + expected + ")");
}

int main() {
    // DHT com m=6 => anel 0..63
    DHT dht(6);

    // Teste 1: adicionar nós
    assertTrue(dht.addNode(10), "addNode(10) should succeed");
    assertTrue(dht.addNode(30), "addNode(30) should succeed");
    assertTrue(dht.addNode(50), "addNode(50) should succeed");

    // Teste 2: PUT/GET
    assertTrue(dht.put("alice", "A"), "put(alice,A) should succeed");
    assertTrue(dht.put("bob", "B"), "put(bob,B) should succeed");

    auto va = dht.get("alice");
    auto vb = dht.get("bob");
    assertTrue(va.has_value(), "get(alice) should exist");
    assertTrue(vb.has_value(), "get(bob) should exist");
    assertEq(*va, "A", "alice value must be A");
    assertEq(*vb, "B", "bob value must be B");

    // Teste 3: DEL
    assertTrue(dht.del("bob"), "del(bob) should delete");
    auto vb2 = dht.get("bob");
    assertTrue(!vb2.has_value(), "get(bob) should be empty after delete");

    // Teste 4: nó responsável (ownerOf)
    int ownerAlice = dht.ownerOf("alice");
    assertTrue(ownerAlice == 10 || ownerAlice == 30 || ownerAlice == 50,
               "ownerOf(alice) must be an existing node");

    // Teste 5: JOIN + rebalance (chave continua acessível)
    assertTrue(dht.addNode(20), "addNode(20) should succeed");
    auto va2 = dht.get("alice");
    assertTrue(va2.has_value() && *va2 == "A", "alice must remain retrievable after join");

    // Teste extra (melhora a entrega): removeNode transfere dados para o sucessor
    dht.put("charlie", "C");
    int ownerCharlie = dht.ownerOf("charlie");
    assertTrue(ownerCharlie != -1, "ownerOf(charlie) should exist");
    assertTrue(dht.removeNode(ownerCharlie), "removeNode(ownerCharlie) should succeed");

    auto vc = dht.get("charlie");
    assertTrue(vc.has_value() && *vc == "C", "charlie must remain retrievable after owner removal");

    cout << "Passed: " << passed << " | Failed: " << failed << "\n";
    if (failed == 0) cout << "All tests OK!\n";

    return failed == 0 ? 0 : 1;
}
