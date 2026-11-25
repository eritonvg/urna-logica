/* teste_usuario.c - Login/progresso P11: casos normais, vazios e erros.
   Cormen 2.1: verificacao de invariantes; sem framework externo. */
#include <string.h>
#include "usuario.h"
#include "apoio.h"

/* Exercita vetor, hash, validacao e persistencia isolada; retorna 0/1.
   Custo O(U^2); remove apenas os arquivos ficticios deste teste. */
int main(void)
{
    const char *caminho = "dados/teste_usuario_temporario.txt";
    Usuarios *u;
    FILE *f;
    char motivo[256], linha[512];
    unsigned long sal;
    int i, ok = 1;
    remove(caminho);
    u = usuarios_abrir(caminho,2042UL,motivo,sizeof motivo);
    verificar(u != NULL && u->n == 0,"arquivo inexistente cria vetor vazio");
    if (u == NULL) return concluir("usuario");
    verificar(usuario_nome_valido("Ana_123") && usuario_nome_valido("abcdefghijklmnop"),"nomes ASCII validos e limite 16");
    verificar(!usuario_nome_valido(NULL) && !usuario_nome_valido("") &&
        !usuario_nome_valido("ab") && !usuario_nome_valido("abcdefghijklmnopq") &&
        !usuario_nome_valido("ana maria") && !usuario_nome_valido("ana;") &&
        !usuario_nome_valido("jos\xc3\xa9"),"nomes vazios, curtos, longos e caracteres invalidos");
    verificar(!usuario_cadastrar(u,"Ana","123","123",motivo,sizeof motivo) && u->n == 0,"senha curta recusada sem alterar vetor");
    verificar(!usuario_cadastrar(u,"Ana","1234","4321",motivo,sizeof motivo) && u->n == 0,"confirmacao diferente recusada");
    verificar(usuario_cadastrar(u,"Ana","Senha_Didatica_42","Senha_Didatica_42",motivo,sizeof motivo),"cadastro normal persiste");
    verificar(!usuario_cadastrar(u,"aNA","outra","outra",motivo,sizeof motivo) && u->n == 1,"usuario repetido ignora caixa");
    verificar(usuario_entrar(u,"ANA","Senha_Didatica_42") == 0,"login correto ignora caixa do usuario");
    verificar(usuario_entrar(u,"Ana","senha_didatica_42") == -1 &&
        usuario_entrar(u,"ausente","1234") == -1 && usuario_entrar(u,"Ana",NULL) == -1,"senha incorreta, usuario ausente e NULL recusados");
    sal = u->itens[0].sal;
    verificar(u->itens[0].hash == usuario_hash("Senha_Didatica_42",sal) &&
        usuario_hash("1234",sal) != 1234UL &&
        usuario_hash("1234",sal) != usuario_hash("1234",sal+1UL),"hash diferente da senha e dependente do sal");
    f = fopen(caminho,"r");
    verificar(f != NULL && fgets(linha,sizeof linha,f) != NULL &&
        strstr(linha,"Senha_Didatica_42") == NULL && strchr(linha,';') != NULL,"arquivo contem hash/sal e nao contem senha em claro");
    if (f != NULL) fclose(f);
    verificar(usuario_salvar_selos(u,0,21U,motivo,sizeof motivo),"salva progresso individual");
    usuarios_destruir(u);
    u = usuarios_abrir(caminho,2042UL,motivo,sizeof motivo);
    verificar(u != NULL && u->n == 1 && u->itens[0].selos == 21U &&
        usuario_entrar(u,"ana","Senha_Didatica_42") == 0,"reabre e preserva login e selos");
    if (u == NULL) { remove(caminho); return concluir("usuario"); }
    for (i = 0; i < 20; i++) {
        char nome[17]; snprintf(nome,sizeof nome,"Pessoa_%d",i);
        if (!usuario_cadastrar(u,nome,"1234","1234",motivo,sizeof motivo)) ok = 0;
    }
    verificar(ok && u->n == 21 && u->itens[1].sal != sal &&
        u->itens[1].selos == 0,"vetor cresce e sal nao repete apos reabrir com mesma seed");
    verificar(!usuario_salvar_selos(u,0,32U,motivo,sizeof motivo) &&
        !usuario_salvar_selos(u,-1,0,motivo,sizeof motivo) && u->itens[0].selos == 21U,"progresso invalido nao altera selos");
    usuarios_destruir(u);
    f = fopen(caminho,"w");
    if (f != NULL) { fputs("Ana;4294967296;123;0\n",f); fclose(f); }
    u = usuarios_abrir(caminho,1UL,motivo,sizeof motivo);
    verificar(u == NULL,"arquivo com overflow uint32 recusado"); usuarios_destruir(u);
    f = fopen(caminho,"w");
    if (f != NULL) { fputs("Ana;1;2;0\naNA;3;4;0\n",f); fclose(f); }
    u = usuarios_abrir(caminho,1UL,motivo,sizeof motivo);
    verificar(u == NULL,"arquivo com usuarios repetidos recusado"); usuarios_destruir(u);
    f = fopen(caminho,"w"); if (f != NULL) fclose(f);
    u = usuarios_abrir(caminho,1UL,motivo,sizeof motivo);
    verificar(u != NULL && u->n == 0,"arquivo vazio aceito"); usuarios_destruir(u);
    u = usuarios_abrir("dados/pasta_usuario_inexistente/usuarios.txt",1UL,motivo,sizeof motivo);
    verificar(u != NULL && !usuario_cadastrar(u,"Ana","1234","1234",motivo,sizeof motivo) &&
        u->n == 0,"falha de escrita informa erro e desfaz cadastro em memoria");
    usuarios_destruir(u); usuarios_destruir(NULL); remove(caminho);
    verificar(usuarios_abrir(NULL,1UL,motivo,sizeof motivo) == NULL &&
        usuario_entrar(NULL,"Ana","1234") == -1 && !usuarios_salvar(NULL,motivo,sizeof motivo),"argumentos invalidos seguros");
    return concluir("usuario");
}
