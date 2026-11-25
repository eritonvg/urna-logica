/* usuario.c - Login/progresso de P11/RQ01. Vetor dinamico proprio e busca
   linear (Cormen 10/11). Hash FNV-1a manual com sal do LCG aleatorio.c.
   DIDATICO: hash rapido/LCG nao sao criptografia forte. Sem senhas reais.
   Formato: nome;sal_decimal;hash_decimal;selos_decimal, uma linha por conta.
   Nao ha suporte a acessos simultaneos nem recuperacao de disco defeituoso. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "usuario.h"

/* Copia explicacao quando houver buffer; sem retorno, O(bytes). */
static void mensagem(char *buf, size_t cap, const char *texto)
{
    if (buf != NULL && cap > 0) snprintf(buf,cap,"%s",texto);
}

/* Converte letra ASCII em minuscula; retorna caractere, O(1). */
static int minuscula(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 'a'-'A' : c;
}

/* Verifica nome sem depender de locale; 1/0, O(bytes). */
int usuario_nome_valido(const char *nome)
{
    size_t i, n;
    if (nome == NULL) return 0;
    n = strlen(nome);
    if (n < 3 || n > 16) return 0;
    for (i = 0; i < n; i++) {
        int c = minuscula((unsigned char)nome[i]);
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return 0;
    }
    return 1;
}

/* XOR e multiplicacao modular mantem o mesmo resultado em long32/long64.
   Sal e senha sao processados sem alocar/copiar senha; O(bytes). */
unsigned long usuario_hash(const char *senha, unsigned long sal)
{
    unsigned long h = 2166136261UL;
    int i;
    for (i = 0; i < 4; i++) {
        h = ((h ^ (sal & 255UL)) * 16777619UL) & 0xffffffffUL;
        sal >>= 8;
    }
    if (senha != NULL) while (*senha) {
        h = ((h ^ (unsigned char)*senha++) * 16777619UL) & 0xffffffffUL;
    }
    return h;
}

/* Busca linear case-insensitive ASCII; indice/-1, O(U*16). */
int usuario_buscar(const Usuarios *u, const char *nome)
{
    int i;
    if (u == NULL || nome == NULL) return -1;
    for (i = 0; i < u->n; i++) {
        size_t j = 0;
        while (u->itens[i].nome[j] && nome[j] &&
               minuscula((unsigned char)u->itens[i].nome[j]) == minuscula((unsigned char)nome[j])) j++;
        if (!u->itens[i].nome[j] && !nome[j]) return i;
    }
    return -1;
}

/* Amplia vetor proprio sem perder anterior no erro; 1/0, O(U). */
static int reservar(Usuarios *u)
{
    Usuario *novo;
    int capacidade;
    if (u->n >= 10000) return 0;
    if (u->n < u->capacidade) return 1;
    capacidade = u->capacidade == 0 ? 8 : u->capacidade*2;
    if (capacidade > 10000) capacidade = 10000;
    novo = realloc(u->itens,(size_t)capacidade*sizeof *novo);
    if (novo == NULL) return 0;
    u->itens = novo; u->capacidade = capacidade;
    return 1;
}

/* Le decimal uint32 manualmente: testa antes de multiplicar; 1/0, O(n). */
static int decimal(const char *s, unsigned long *valor)
{
    unsigned long v = 0;
    if (*s == '\0') return 0;
    while (*s) {
        unsigned long d;
        if (*s < '0' || *s > '9') return 0;
        d = (unsigned long)(*s++ - '0');
        if (v > (0xffffffffUL-d)/10UL) return 0;
        v = v*10UL+d;
    }
    *valor = v; return 1;
}

/* Libera somente memoria possuida; NULL permitido, O(1). */
void usuarios_destruir(Usuarios *u)
{
    if (u != NULL) { free(u->itens); free(u); }
}

/* Carrega linhas completas, rejeitando corrupcao/duplicidade para nao
   sobrescrever silenciosamente contas. Arquivo ausente: vazio. O(U^2). */
Usuarios *usuarios_abrir(const char *caminho, unsigned long semente, char *motivo, size_t cap)
{
    Usuarios *u;
    FILE *f;
    char linha[256];
    int ok = 1;
    if (caminho == NULL || *caminho == '\0' || strlen(caminho) >= 512) {
        mensagem(motivo,cap,"Caminho de usuarios invalido."); return NULL;
    }
    u = calloc(1,sizeof *u);
    if (u == NULL) { mensagem(motivo,cap,"Sem memoria para usuarios."); return NULL; }
    strcpy(u->caminho,caminho); aleatorio_iniciar(&u->gerador,semente);
    f = fopen(caminho,"r");
    if (f == NULL) { mensagem(motivo,cap,"Nenhuma conta carregada; cadastre seu usuario."); return u; }
    while (fgets(linha,sizeof linha,f) != NULL) {
        char *campos[4], *p;
        int n = 1;
        unsigned long sal, hash, selos;
        size_t tam = strlen(linha);
        if (strchr(linha,'\n') == NULL && !feof(f)) { ok = 0; break; }
        while (tam > 0 && (linha[tam-1] == '\r' || linha[tam-1] == '\n')) linha[--tam] = '\0';
        if (tam == 0) continue;
        campos[0] = linha;
        for (p = linha; *p; p++) if (*p == ';') {
            if (n == 4) break;
            *p = '\0'; campos[n++] = p+1;
        }
        if (*p || n != 4 || !usuario_nome_valido(campos[0]) ||
            !decimal(campos[1],&sal) || !decimal(campos[2],&hash) ||
            !decimal(campos[3],&selos) || selos > 31UL ||
            usuario_buscar(u,campos[0]) >= 0 || !reservar(u)) { ok = 0; break; }
        strcpy(u->itens[u->n].nome,campos[0]);
        u->itens[u->n].sal = sal; u->itens[u->n].hash = hash;
        u->itens[u->n++].selos = (unsigned int)selos;
    }
    if (ferror(f)) ok = 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok) {
        usuarios_destruir(u); mensagem(motivo,cap,"Arquivo de usuarios invalido ou ilegivel; nao foi alterado."); return NULL;
    }
    mensagem(motivo,cap,"Usuarios carregados."); return u;
}

/* Salva apenas nome/sal/hash/selos, verifica inclusive fclose; 1/0, O(U).
   Escrita simples didatica: recomenda-se copia de seguranca do arquivo. */
int usuarios_salvar(const Usuarios *u, char *motivo, size_t cap)
{
    FILE *f;
    int i, ok = 1;
    if (u == NULL) { mensagem(motivo,cap,"Usuarios invalidos."); return 0; }
    f = fopen(u->caminho,"w");
    if (f == NULL) { mensagem(motivo,cap,"Nao foi possivel salvar usuarios; confira pasta e permissao."); return 0; }
    for (i = 0; i < u->n; i++) {
        const Usuario *v = &u->itens[i];
        if (fprintf(f,"%s;%lu;%lu;%u\n",v->nome,v->sal,v->hash,v->selos) < 0) ok = 0;
    }
    if (fclose(f) != 0) ok = 0;
    mensagem(motivo,cap,ok ? "Usuarios e progresso salvos." : "Falha ao gravar usuarios; confira o disco.");
    return ok;
}

/* Valida e persiste cadastro, nunca guarda senha em struct; 1/0, O(U).
   Sal distinto das contas existentes mesmo com semente repetida. */
int usuario_cadastrar(Usuarios *u, const char *nome, const char *senha,
                     const char *confirmacao, char *motivo, size_t cap)
{
    Usuario v;
    int i, repetido;
    if (u == NULL || !usuario_nome_valido(nome)) {
        mensagem(motivo,cap,"Usuario: use 3 a 16 letras, numeros ou _."); return 0;
    }
    if (senha == NULL || strlen(senha) < 4 || strlen(senha) > 64 ||
        strchr(senha,'\n') != NULL || strchr(senha,'\r') != NULL) {
        mensagem(motivo,cap,"Senha: use de 4 a 64 caracteres, sem quebra de linha."); return 0;
    }
    if (confirmacao == NULL || strcmp(senha,confirmacao) != 0) {
        mensagem(motivo,cap,"As senhas nao conferem. Tente cadastrar novamente."); return 0;
    }
    if (usuario_buscar(u,nome) >= 0) {
        mensagem(motivo,cap,"Usuario ja cadastrado (maiusculas e minusculas sao iguais)."); return 0;
    }
    if (!reservar(u)) { mensagem(motivo,cap,"Sem espaco para novo usuario."); return 0; }
    do {
        v.sal = aleatorio_proximo(&u->gerador); repetido = 0;
        for (i = 0; i < u->n; i++) if (u->itens[i].sal == v.sal) repetido = 1;
    } while (repetido);
    strcpy(v.nome,nome); v.hash = usuario_hash(senha,v.sal); v.selos = 0;
    u->itens[u->n++] = v;
    if (!usuarios_salvar(u,motivo,cap)) { u->n--; return 0; }
    mensagem(motivo,cap,"Cadastro concluido. Escolha 1) Entrar para jogar."); return 1;
}

/* Busca e confere hash com sal salvo; indice/-1, O(U+bytes). */
int usuario_entrar(const Usuarios *u, const char *nome, const char *senha)
{
    int i = usuario_buscar(u,nome);
    if (i < 0 || senha == NULL || strlen(senha) < 4 || strlen(senha) > 64) return -1;
    return usuario_hash(senha,u->itens[i].sal) == u->itens[i].hash ? i : -1;
}

/* Atualiza somente os cinco bits permitidos e salva; 1/0, O(U). */
int usuario_salvar_selos(Usuarios *u, int indice, unsigned int selos, char *motivo, size_t cap)
{
    unsigned int antes;
    if (u == NULL || indice < 0 || indice >= u->n || selos > 31U) {
        mensagem(motivo,cap,"Progresso ou usuario invalido."); return 0;
    }
    antes = u->itens[indice].selos; u->itens[indice].selos = selos;
    if (!usuarios_salvar(u,motivo,cap)) { u->itens[indice].selos = antes; return 0; }
    return 1;
}
