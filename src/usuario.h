/* usuario.h - Login e progresso didaticos, complemento de P11/RQ01.
   Vetor proprio e busca linear: Cormen 10 e 11 (contexto de dicionarios).
   FNV-1a com sal NAO e criptografia forte: nao usar senhas reais. */
#ifndef USUARIO_H
#define USUARIO_H
#include <stddef.h>
#include "aleatorio.h"
typedef struct {
    char nome[17];
    unsigned long sal, hash;
    unsigned int selos;
} Usuario;
typedef struct {
    Usuario *itens;
    int n, capacidade;
    char caminho[512];
    Aleatorio gerador;
} Usuarios;
/* Valida 3..16 caracteres ASCII alfanumericos/underscore; 1/0, O(n). */
int usuario_nome_valido(const char *nome);
/* FNV-1a 32 bits: quatro bytes do sal (menor primeiro), depois senha.
   Retorna hash; NULL equivale a senha vazia; O(tamanho da senha). */
unsigned long usuario_hash(const char *senha, unsigned long sal);
/* Carrega vetor; arquivo ausente representa cadastro vazio, sem cria-lo.
   Retorna dono/NULL e motivo; arquivo malformado e recusado. O(U^2). */
Usuarios *usuarios_abrir(const char *caminho, unsigned long semente, char *motivo, size_t cap);
/* Libera vetor e dono, NULL permitido; O(1). */
void usuarios_destruir(Usuarios *u);
/* Busca nome sem diferenciar caixa; indice/-1, O(U). */
int usuario_buscar(const Usuarios *u, const char *nome);
/* Regrava arquivo, sem senha em claro; 1/0 e motivo, O(U). */
int usuarios_salvar(const Usuarios *u, char *motivo, size_t cap);
/* Valida nome/senha de 4..64 bytes, confirmacao e duplicidade. Sal proprio.
   Persiste cadastro; retorna 1/0 e motivo, O(U); limite 10000 usuarios. */
int usuario_cadastrar(Usuarios *u, const char *nome, const char *senha,
                     const char *confirmacao, char *motivo, size_t cap);
/* Autentica sem alterar dados; indice/-1, O(U + tamanho da senha). */
int usuario_entrar(const Usuarios *u, const char *nome, const char *senha);
/* Atualiza e persiste os cinco bits dos selos; 1/0 e motivo, O(U).
   Em falha de escrita restaura o valor anterior na memoria. */
int usuario_salvar_selos(Usuarios *u, int indice, unsigned int selos, char *motivo, size_t cap);
#endif
