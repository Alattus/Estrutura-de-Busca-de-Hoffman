#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <queue>
#include <sstream>
#include <sys/stat.h> // POSIX: Para stat()
#include <cstdlib>    // Para system()
#include <algorithm>

// --- Estruturas de Dados ---

// Nó da árvore de Huffman
struct Node {
    std::string palavra;
    int frequencia;
    Node *esquerda, *direita;

    Node(std::string p, int f) : palavra(p), frequencia(f), esquerda(nullptr), direita(nullptr) {}
};

// Comparador para a fila de prioridade (Min-Heap)
struct CompararNos {
    bool operator()(Node* l, Node* r) {
        // Queremos o menor no topo
        return l->frequencia > r->frequencia;
    }
};

// --- Funções Auxiliares ---

// Função simples para limpar palavras
std::string limparPalavra(std::string s) {
    std::string limpa = "";
    for (char c : s) {
        // Mantém letras, números e hífens. 0xC3 é byte comum em UTF-8 pt-br
        if (isalnum(c) || c == '-' || static_cast<unsigned char>(c) == 0xC3) { 
             limpa += c;
        }
    }
    return (limpa.empty()) ? s : limpa;
}

// Gera o arquivo input.dat se não existir
void gerarInputPadrao() {
    struct stat st = {0};
    if (stat("data", &st) == -1) {
        // Comando Linux/Unix para criar pasta
        std::system("mkdir -p data"); 
    }

    std::ofstream arquivo("data/input.dat");
    if (arquivo.is_open()) {
        // FRASE 1 (Similar em tamanho à original, mas tema diferente)
        // Original: O computador executa instruções em alta velocidade e processa dados com precisão.
        arquivo << "A internet conecta dispositivos em escala global e transmite pacotes com rapidez." << std::endl;
        
        arquivo << std::endl; // Separador

        // FRASE 2
        // Original: A memória armazena informações que são acessadas rapidamente pela CPU.
        arquivo << "O servidor hospeda arquivos que sao distribuidos virtualmente pela rede." << std::endl;
        
        arquivo << std::endl; // Separador

        // FRASE 3
        // Original: Os sistemas operacionais controlam os recursos e coordenam as tarefas do processador.
        arquivo << "Os protocolos digitais gerenciam o trafego e garantem a integridade da conexao." << std::endl;
        
        arquivo.close();
        std::cout << "[Info] Arquivo data/input.dat gerado com novos textos padrao." << std::endl;
    }
}

// Percorre a árvore para gerar os códigos (Recursivo)
void gerarCodigos(Node* raiz, std::string str, std::map<std::string, std::string>& huffmanCode) {
    if (!raiz) return;

    // Se é um nó folha
    if (!raiz->esquerda && !raiz->direita) {
        huffmanCode[raiz->palavra] = str;
    }

    gerarCodigos(raiz->esquerda, str + "0", huffmanCode);
    gerarCodigos(raiz->direita, str + "1", huffmanCode);
}

// Serializa a árvore para o arquivo de saída
void salvarArvore(Node* raiz, std::ofstream& out, std::string prefixo = "") {
    if (!raiz) return;
    
    if (!raiz->esquerda && !raiz->direita) {
        out << prefixo << "|__ " << raiz->palavra << " (" << raiz->frequencia << ")" << std::endl;
    } else {
        out << prefixo << "|__ [NO INTERNO: " << raiz->frequencia << "]" << std::endl;
    }
    
    salvarArvore(raiz->esquerda, out, prefixo + "   ");
    salvarArvore(raiz->direita, out, prefixo + "   ");
}

// Libera memória da árvore
void deletarArvore(Node* raiz) {
    if (!raiz) return;
    deletarArvore(raiz->esquerda);
    deletarArvore(raiz->direita);
    delete raiz;
}

// --- Lógica Principal de Processamento ---

void processarTexto(int idTexto, const std::string& textoCompleto, std::ofstream& saida) {
    if (textoCompleto.empty()) return;

    // 1. Tokenização e Contagem de Frequência
    std::map<std::string, int> frequencias;
    std::vector<std::string> ordemOriginal; 
    std::stringstream ss(textoCompleto);
    std::string palavraTemp;

    while (ss >> palavraTemp) {
        frequencias[palavraTemp]++;
        ordemOriginal.push_back(palavraTemp);
    }

    // 2. Construção da Árvore de Huffman
    std::priority_queue<Node*, std::vector<Node*>, CompararNos> pq;

    for (auto const& [key, val] : frequencias) {
        pq.push(new Node(key, val));
    }

    // Caso especial: apenas 1 palavra
    if (pq.size() == 1) {
        Node* unico = pq.top(); pq.pop();
        Node* raiz = new Node("", unico->frequencia);
        raiz->esquerda = unico;
        pq.push(raiz);
    }

    while (pq.size() != 1) {
        Node *esquerdo = pq.top(); pq.pop();
        Node *direito = pq.top();  pq.pop();

        int soma = esquerdo->frequencia + direito->frequencia;
        Node *novoNo = new Node("", soma); 
        novoNo->esquerda = esquerdo;
        novoNo->direita = direito;

        pq.push(novoNo);
    }

    Node* raiz = pq.top();

    // 3. Geração dos Códigos Binários
    std::map<std::string, std::string> huffmanCode;
    gerarCodigos(raiz, "", huffmanCode);

    if (huffmanCode.size() == 1) {
        huffmanCode[raiz->esquerda->palavra] = "0";
    }

    // 4. Escrita no output.dat
    saida << "========================================" << std::endl;
    saida << "TEXTO ID: " << idTexto << std::endl;
    saida << "========================================" << std::endl;
    
    saida << "--- 1. Tabela de Codigos ---" << std::endl;
    for (auto const& [key, val] : huffmanCode) {
        saida << key << ": " << val << std::endl;
    }

    saida << "\n--- 2. Estrutura da Arvore ---" << std::endl;
    salvarArvore(raiz, saida);

    saida << "\n--- 3. Texto Comprimido (Binario) ---" << std::endl;
    std::string stringCodificada = "";
    for (const std::string& p : ordemOriginal) {
        stringCodificada += huffmanCode[p];
    }
    saida << stringCodificada << std::endl;

    saida << "\n--- 4. Dados para Decodificacao (Original) ---" << std::endl;
    saida << textoCompleto << std::endl << std::endl;

    deletarArvore(raiz);
}

int main() {
    gerarInputPadrao();

    std::ifstream entrada("data/input.dat");
    std::ofstream saida("data/output.dat");

    if (!entrada.is_open() || !saida.is_open()) {
        std::cerr << "Erro ao abrir arquivos na pasta 'data/'." << std::endl;
        return 1;
    }

    std::string linha;
    std::string bufferTexto = "";
    int contadorTextos = 1;

    std::cout << "Iniciando compressao..." << std::endl;

    while (getline(entrada, linha)) {
        if (linha.empty()) {
            if (!bufferTexto.empty()) {
                processarTexto(contadorTextos++, bufferTexto, saida);
                bufferTexto = "";
            }
        } else {
            if (!bufferTexto.empty()) bufferTexto += " ";
            bufferTexto += linha;
        }
    }

    if (!bufferTexto.empty()) {
        processarTexto(contadorTextos++, bufferTexto, saida);
    }

    entrada.close();
    saida.close();

    std::cout << "Processo concluido! Verifique o arquivo 'data/output.dat'." << std::endl;

    return 0;
}