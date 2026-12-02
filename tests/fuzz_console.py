"""Campanha deterministica de entradas hostis; saida fica em arquivo limitado."""
import argparse
import os
from pathlib import Path
import random
import subprocess
import tempfile


def main():
    """Exercita menus reais, EOF truncado, bytes e tabelas CSV locais."""
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", default="build_san/urna")
    parser.add_argument("--casos", type=int, default=400)
    parser.add_argument("--timeout", type=int, default=30)
    args = parser.parse_args()
    raiz = Path(__file__).resolve().parents[1]
    r = random.Random(0xC0FFEE)
    demo = (raiz / "dados/demo_completa.txt").read_bytes()
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1:halt_on_error=1",
               UBSAN_OPTIONS="halt_on_error=1:print_stacktrace=1")
    with tempfile.TemporaryDirectory(prefix="fuzz-", dir=raiz / "build") as pasta:
        pasta = Path(pasta)
        tabelas = [b"", b"cabecalho errado\n", b"\0\xff\n",
                   (raiz / "dados/registros.csv").read_bytes()]
        if tabelas[-1].splitlines():
            tabelas.append(tabelas[-1] + b"\n" + tabelas[-1].splitlines()[1] + b"\n")
        tabelas += [b"id,zona,secao,opcao,timestamp,status\n" + b"9" * 200000 + b"\n"]
        arquivos = []
        for i, conteudo in enumerate(tabelas):
            p = pasta / f"caso{i}.csv"
            p.write_bytes(conteudo)
            arquivos.append(p)
        arquivos.append(pasta / "inexistente.csv")
        tokens = [b"", b"-1", b"99999999999999999999999999999999", b"0", b"1",
                  b"2", b"3", b"4", b"5", b"6", b"AJUDA", b"R", b"MOVER FILA LISTA",
                  b"\0\xff\xfe", b"A" * 200000, b"%s%n%p"]
        for caso in range(args.casos):
            if caso < len(arquivos):
                entrada = b"1\n1\n5\n" + str(arquivos[caso]).encode() + b"\n0\n0\n"
            elif caso % 4 == 0:
                entrada = demo[:r.randrange(len(demo) + 1)]
            else:
                entrada = b"\n".join(r.choice(tokens) if r.randrange(3) else
                                      r.randbytes(r.randrange(200)) for _ in range(r.randrange(40)))
            with tempfile.TemporaryFile() as saida:
                try:
                    p = subprocess.run([str(raiz / args.bin)], input=entrada,
                                       stdout=saida, stderr=subprocess.PIPE, cwd=raiz,
                                       env=env, timeout=args.timeout)
                except subprocess.TimeoutExpired:
                    (pasta.parent / "console_timeout.bin").write_bytes(entrada)
                    raise
            if p.returncode != 0 or b"Sanitizer" in p.stderr or b"runtime error:" in p.stderr:
                (pasta.parent / "console_falha.bin").write_bytes(entrada)
                raise AssertionError((caso, p.returncode, p.stderr.decode(errors="replace")))
    print(f"FUZZ console: {args.casos} processos, seed=0xc0ffee; EOF, binario, linhas de 200KB, numeros e CSV; 0 crashes/timeouts/ASan/UBSan.")


if __name__ == "__main__":
    main()
