@echo off
rem Urna Logica P11/P12: gcc C99, sem bibliotecas externas.
if not exist resultados mkdir resultados
gcc -Wall -Wextra -std=c99 -pedantic -Isrc -o urna.exe src\main.c src\jogo.c src\relatorio.c src\usuario.c src\aleatorio.c src\registro.c src\ordenacao.c src\pilha.c src\fila.c src\lista.c src\triagem.c src\grafo.c src\estado.c src\avl.c src\busca.c
if errorlevel 1 goto falha
echo Compilacao concluida. Execute urna.exe nesta pasta.
exit /b 0
:falha
echo Falha: confira se gcc.exe do Dev-C++ esta no PATH.
exit /b 1
