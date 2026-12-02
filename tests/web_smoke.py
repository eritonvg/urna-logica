"""Joga pela interface real file://; nenhuma chamada direta a API do jogo.

Requer Python + Playwright/Chromium, somente para verificacao visual.
Execucao: python3 tests/web_smoke.py (apos make web).
"""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright, expect


def main():
    """Exercita cliques, recusas, cinco fases, Solver e viewport estreito."""
    raiz = Path(__file__).resolve().parents[1]
    capturas = raiz / "docs" / "web"
    capturas.mkdir(parents=True, exist_ok=True)
    erros, rede = [], []
    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page(viewport={"width": 1440, "height": 1060}, device_scale_factor=1)
        page.on("pageerror", lambda erro: erros.append(str(erro)))
        page.on("console", lambda msg: erros.append(msg.text) if msg.type == "error" else None)
        page.on("request", lambda req: rede.append(req.url) if req.url.startswith(("http:", "https:")) else None)
        page.goto((raiz / "dist" / "urna_logica.html").as_uri())
        expect(page.locator("#app")).to_be_visible()
        expect(page.locator("#app h1")).to_have_text("Cada ficha no seu lugar.")

        def captura(nome):
            """Salva estado efetivamente renderizado, sem animacoes intermediarias."""
            if "--preservar-capturas" not in sys.argv or not (capturas / nome).exists() or nome in ("fase1_1000.png", "fase1_1000000.png"):
                page.screenshot(path=str(capturas / nome), full_page=True, animations="disabled")
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"), nome
            print(f"Screenshot: docs/web/{nome}")

        def clicar(texto):
            """Usa nome acessivel exato para nao clicar em outra fase."""
            page.get_by_role("button", name=texto, exact=True).click()
            page.wait_for_function("!ocupado")

        def esperar():
            """Aguarda a pintura do aviso e a chamada C terminarem."""
            page.wait_for_function("!ocupado")

        expect(page.locator("#quantidade")).to_have_value("100")
        assert page.evaluate("tempo(0)") == "menos de 0,1 ms (rápido demais para o relógio do navegador)"
        for n in [10, 100, 1000, 10000, 100000, 1000000]:
            page.locator(f'[data-quantidade="{n}"]').click()
            expect(page.locator("#quantidade")).to_have_value(str(n))
            assert page.locator("#quantidade-slider").get_attribute("aria-valuetext") == f"{n:,}".replace(",", ".") + " fichas"
        for invalido in [9, 1000001]:
            page.locator("#quantidade").fill(str(invalido))
            clicar("Gerar e embaralhar lote")
            assert not page.locator("#quantidade").evaluate("el => el.checkValidity()")
            assert page.evaluate("estado.jogo.fase1.n") == 100
        page.locator("#quantidade-slider").fill("0")
        expect(page.locator("#quantidade")).to_have_value("10")
        clicar("Gerar e embaralhar lote")
        esperar()
        expect(page.locator(".record")).to_have_count(10)
        page.locator("#quantidade").fill("1000")
        expect(page.locator("#quantidade-slider")).to_have_value("400")
        clicar("Gerar e embaralhar lote")
        esperar()
        clicar("Comparar os três")
        esperar()
        expect(page.locator(".record")).to_have_count(48)
        expect(page.locator(".chart-row")).to_have_count(3)
        print("N=1000, tempos C no Chromium (ms):", page.evaluate("estado.jogo.fase1.metricas.map(m=>({nome:m.nome,ms:m.tempo}))"))
        captura("fase1_1000.png")
        page.evaluate("""() => {
            window.avisosPintados = [];
            new MutationObserver(() => {
                if(document.querySelector('.busy')) requestAnimationFrame(() => {
                    if(document.querySelector('.busy')) avisosPintados.push(document.querySelector('.busy').textContent);
                });
            }).observe(document.getElementById('app'), {childList:true});
        }""")
        page.locator('[data-quantidade="1000000"]').click()
        inicio = page.evaluate("performance.now()")
        clicar("Gerar e embaralhar lote")
        esperar()
        geracao = page.evaluate("performance.now()") - inicio
        expect(page.get_by_role("button", name="Bubble Sort", exact=True)).to_be_disabled()
        inicio = page.evaluate("performance.now()")
        clicar("Comparar os três")
        esperar()
        comparacao = page.evaluate("performance.now()") - inicio
        expect(page.locator(".chart-row")).to_have_count(2)
        expect(page.locator(".notice")).to_contain_text("pula Bubble")
        expect(page.locator(".record")).to_have_count(48)
        expect(page.locator(".tiny-note").filter(has_text="Mostrando 24 de 1.000.000")).to_have_count(2)
        assert page.evaluate("estado.jogo.fase1.metricas.filter(m=>m.medido).every(m=>m.auditado)")
        assert page.evaluate("avisosPintados.some(a=>a.startsWith('Gerando')) && avisosPintados.some(a=>a.startsWith('Ordenando'))")
        print(f"N=1000000, criterio 4: gerar+embaralhar+UI={geracao:.1f} ms; comparar Merge+Quick+auditorias+UI={comparacao:.1f} ms; total={geracao+comparacao:.1f} ms")
        print("N=1000000, tempos C no Chromium (ms):", page.evaluate("estado.jogo.fase1.metricas.filter(m=>m.medido).map(m=>({nome:m.nome,ms:m.tempo,comparacoes:m.comparacoes}))"))
        captura("fase1_1000000.png")
        for criterio in [1, 2, 3]:
            page.locator("#criterio").select_option(str(criterio))
            expect(page.get_by_role("button", name="Quick Sort", exact=True)).to_be_disabled()
            clicar("Comparar os três")
            esperar()
            expect(page.locator(".chart-row")).to_have_count(1)
            expect(page.locator(".notice")).to_contain_text("somente Merge Sort")
            print(f"N=1000000, criterio {criterio}: Quick/Bubble bloqueados; Merge ms=", page.evaluate("estado.jogo.fase1.metricas[1].tempo"))
        page.locator('[data-quantidade="100"]').click()
        clicar("Gerar e embaralhar lote")
        esperar()

        page.locator("#criterio").select_option("1")
        clicar("Bubble Sort")
        esperar()
        expect(page.locator(".notice")).to_contain_text("Ordem incompleta")
        page.locator("#criterio").select_option("4")
        clicar("Comparar os três")
        esperar()
        expect(page.locator(".learned")).to_contain_text("SELO 1 CONQUISTADO")
        expect(page.locator(".chart-row")).to_have_count(3)
        captura("fase1.png")

        clicar("Ir para a fase 2 →")
        page.locator("#movimento-1").click()
        expect(page.locator(".notice")).to_contain_text("RECUSADO")
        page.locator("#movimento-2").click()
        page.locator("#movimento-1").click()
        page.locator("#movimento-1").click()
        expect(page.locator(".notice")).to_contain_text("E3 nao pode ir para a LISTA")
        captura("fase2.png")
        for acao in [4, 1, 3, 4, 1]:
            page.locator(f"#movimento-{acao}").click()
        expect(page.locator(".learned")).to_contain_text("SELO 2 CONQUISTADO")

        clicar("Ir para a fase 3 →")
        page.locator('[data-api="web_f3_move"][data-args="[2]"]').click()
        page.locator('[data-api="web_f3_move"][data-args="[3]"]').click()
        expect(page.locator(".notice")).to_contain_text("RECUSADO")
        page.locator('[data-api="web_f3_move"][data-args="[4]"]').click()
        captura("fase3.png")
        for destino in [2, 3, 5]:
            page.locator(f'[data-api="web_f3_move"][data-args="[{destino}]"]').click()
        expect(page.locator(".learned")).to_contain_text("SELO 3 CONQUISTADO")

        clicar("Ir para a fase 4 →")
        clicar("1 · São iguais")
        expect(page.locator(".notice")).to_contain_text("Resposta incorreta")
        clicar("2 · São diferentes")
        clicar("1 · São iguais")
        for chave in [10, 20, 30]:
            page.locator("#numero-arvore").fill(str(chave))
            clicar("Colocar na árvore")
        expect(page.locator(".hint")).to_contain_text("Rotacao simples a esquerda")
        expect(page.locator(".tree text").first).to_be_visible()
        captura("fase4.png")
        page.locator("#numero-arvore").fill("20")
        clicar("Procurar número")
        expect(page.locator(".notice")).to_contain_text("Encontrada")
        page.locator("#numero-arvore").fill("-1")
        clicar("Procurar número")
        expect(page.locator(".notice")).to_contain_text("Inexistente")
        clicar("Terminar e ganhar o selo 4")

        clicar("Ir para a fase 5 →")
        captura("fase5.png")
        clicar("Executar auditoria e comparar buscas")
        expect(page.locator(".celebration h2")).to_have_text("O cofre está aberto!")
        expect(page.locator("#progresso")).to_have_text("5 de 5 selos · Cofre aberto!")
        expect(page.locator("tbody tr")).to_have_count(6)
        captura("cofre_aberto.png")

        page.locator("#abrir-solver").click()
        page.locator('.solver-buttons [data-args="[6]"]').click()
        expect(page.locator(".chart-row")).to_have_count(3)
        clicar("Próxima fase da demonstração")
        clicar("Próximo passo do replay")
        clicar("Próximo passo do replay")
        captura("solver2_replay.png")
        while page.get_by_role("button", name="Próximo passo do replay", exact=True).count():
            clicar("Próximo passo do replay")
        clicar("Próxima fase da demonstração")
        expect(page.locator("tbody tr")).to_have_count(6)
        clicar("Próxima fase da demonstração")
        captura("solver4_avl.png")
        clicar("Próxima fase da demonstração")
        expect(page.locator(".celebration")).to_contain_text("ilustrativo")
        expect(page.locator("#progresso")).to_have_text("5 de 5 selos · Cofre aberto!")
        captura("solver5_relatorio.png")

        clicar("Recomeçar investigação")
        clicar("Apagar e recomeçar")
        expect(page.locator("#progresso")).to_contain_text("0 de 5 selos")
        page.locator("#abrir-solver").click()
        page.locator('.solver-buttons [data-args="[5]"]').click()
        expect(page.locator(".celebration")).to_contain_text("ilustrativo")
        expect(page.locator("#progresso")).to_contain_text("0 de 5 selos")
        clicar("Recomeçar investigação")
        clicar("Apagar e recomeçar")
        page.set_viewport_size({"width": 390, "height": 844})
        captura("mobile.png")
        assert not erros, erros
        assert not rede, rede
        print("WEB: file://; cinco fases jogadas por cliques; cinco selos; cofre aberto.")
        print("SOLVER: cinco fases em sequencia; BFS real com replay; nenhum selo manual concedido.")
        print("NAVEGADOR: 0 erros de console/JavaScript; 0 requisicoes HTTP; desktop e mobile sem overflow.")
        browser.close()


if __name__ == "__main__":
    main()
