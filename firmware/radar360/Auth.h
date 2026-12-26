#pragma once
// Entrada no painel: pagina propria com sessao em cookie (sem a caixa do navegador).
// A senha nao viaja: o aparelho manda um numero de uso unico e o navegador devolve o SHA-256 dele com usuario e senha.
// Senha esquecida: segurando o botao do aparelho por 10 s aparece um codigo de 6 numeros, valido por 5 minutos.
#include <Arduino.h>

void authBegin();                       // carrega as sessoes abertas
String authNonce();                     // desafio de uso unico (2 min)
// Confere a resposta do desafio. Devolve o codigo da sessao nova ou "" (errado ou bloqueado).
String authLogin(const char *user, const char *nonce, const char *resp, bool keep);
String authOpen(bool keep);             // cria uma sessao sem conferir (depois do codigo do botao)
bool authCookie(const String &cookie);  // cabecalho Cookie do pedido tem uma sessao valida?
void authClose(const String &cookie);   // sair
void authCloseOthers(const String &cookie);   // senha trocada: so quem trocou continua
int  authCount();
uint32_t authWaitSecs();                // tentativas demais: segundos ate poder tentar de novo

void authCodeNew();                     // gera o codigo (chamado pela tela)
bool authCodeText(char *out, size_t n, uint32_t *left);   // codigo na tela e segundos restantes; false = nao ha
void authCodeCancel();
int  authCodeCheck(const char *code);   // 1 certo (e gasta o codigo), 0 errado, -1 nao ha codigo ou venceu
