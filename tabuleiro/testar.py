"""Regressões dos dados publicados pelo C e da edição física (sem ordenar)."""
import json
import unittest
from pathlib import Path

import pymupdf
import edicao2

ROOT = Path(__file__).resolve().parent


class EdicaoDois(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dados = json.loads((ROOT/'dados/cartas.json').read_text())
        cls.indice = {d['id']: d for d in cls.dados['cartas']}
        cls.cartas = json.loads((ROOT/'dados/baralho_impressao.json').read_text())

    def test_validacao_original(self):
        self.assertEqual(self.dados['falhas'], 0)
        self.assertEqual(self.dados['validadas'], 69)
        self.assertEqual(len(self.dados['lotes']), 15)
        self.assertEqual(len(self.dados['cartas']), 81)

    def test_recorte_cover_e_focos(self):
        for nome in edicao2.FOCOS_ARTE:
            for w, h in [(54, 32), (45, 34), (32, 54)]:
                dx, dy, largura, altura = edicao2.recorte_arte(nome, 1024, 1024, w, h)
                self.assertLessEqual(dx, 0);self.assertLessEqual(dy, 0)
                self.assertGreaterEqual(dx+largura, w-1e-9)
                self.assertGreaterEqual(dy+altura, h-1e-9)
        cabecas = {'bubble': (.27, .83), 'merge': (.14, .52), 'quick': (.06, .44),
                   'bubble_lendario': (.19, .55), 'merge_lendario': (.06, .3),
                   'quick_lendario': (.02, .45), 'avl_lendario': (.025, .5)}
        for nome, (topo, base) in cabecas.items():
            _, dy, _, altura = edicao2.recorte_arte(nome, 1024, 1024, 54, 32)
            self.assertGreaterEqual(topo, (dy+altura-32)/altura, nome)
            self.assertLessEqual(base, (dy+altura)/altura, nome)

    def test_casos_conhecidos(self):
        for sufixo, esperado in [('01', [6, 5, 5]), ('02', [6, 4, 6]), ('03', [6, 4, 6])]:
            self.assertEqual([self.indice[t+sufixo]['comparacoes'] for t in 'BMQ'], esperado)
        self.assertEqual(self.indice['M04']['final'], ['1D', '2B', '4A', '4C'])
        self.assertEqual(self.indice['Q04']['final'], ['1D', '2B', '4C', '4A'])

    def test_tabela_e_confrontos(self):
        exclusivas, compartilhadas, empates = [0]*3, [0]*3, 0
        for lote in self.dados['lotes']:
            ds = [self.indice[c] for c in lote['resultados']]
            self.assertTrue(all(d['entrada'] == ds[0]['entrada'] for d in ds))
            contagens = [d['comparacoes'] for d in ds]
            melhores = [i for i, v in enumerate(contagens) if v == min(contagens)]
            self.assertEqual(lote['melhores'], melhores)
            empates += len(melhores) > 1
            for i in melhores:
                (exclusivas if len(melhores) == 1 else compartilhadas)[i] += 1
            self.assertEqual(len(lote['confrontos']), 9)
            for par in lote['confrontos']:
                dif = contagens[par['a']]-contagens[par['b']]
                self.assertEqual(par['vencedor'], 1 if dif < 0 else 2 if dif > 0 else 0)
                self.assertEqual(par['dano_a'], max(dif, 0))
                self.assertEqual(par['dano_b'], max(-dif, 0))
                self.assertEqual(par['dano_por_erro'], max(abs(dif), 1))
        self.assertEqual(self.dados['vencedores'], dict(exclusivas=exclusivas, compartilhadas=compartilhadas, lotes_empatados=empates))
        self.assertEqual(exclusivas[0], 0)
        self.assertEqual(compartilhadas[0], 0)

    def test_bubble_sem_parada_e_estabilidade(self):
        for n in range(1, 16):
            b = self.indice[f'B{n:02d}']
            self.assertEqual(b['comparacoes'], 6)
            self.assertEqual(len(b['eventos']), 3)
            for tipo in 'BM':
                d = self.indice[f'{tipo}{n:02d}']
                for valor in {v[:-1] for v in d['entrada']}:
                    self.assertEqual([v for v in d['entrada'] if v[:-1] == valor], [v for v in d['final'] if v[:-1] == valor])

    def test_inventario_e_equilibrio(self):
        self.assertEqual(len(self.cartas), 77)
        self.assertEqual(len({d['id'] for d in self.cartas}), 77)
        for t, n in [('Lote', 15), ('Triagem', 16), ('AVL', 15), ('Sorte', 12)]:
            self.assertEqual(sum(d['tipo'] == t for d in self.cartas), n)
        criaturas = [d for d in self.cartas if d['id'].startswith('C')]
        self.assertEqual(len(criaturas), 26)
        self.assertEqual(sum(d['raridade'].startswith('★') for d in criaturas), 4)
        for tipo, n, pv in [('Bubble', 6, 20), ('Merge', 5, 16), ('Quick', 5, 14)]:
            comuns = [d for d in criaturas if d['tipo'] == tipo and d['raridade'].startswith('●')]
            self.assertEqual(len(comuns), n)
            self.assertTrue(all(d['pv'] == pv for d in comuns))

    def test_exemplo_duelo(self):
        e = self.dados['exemplo_duelo']
        self.assertEqual(e['comparacoes_ana'], self.indice['M01']['comparacoes'])
        self.assertEqual(e['comparacoes_beto'], self.indice['B01']['comparacoes'])
        self.assertEqual(e['dano_beto'], 1)
        self.assertEqual(e['beto_pv_depois'], e['beto_pv_ajustado']-e['dano_beto'])
        self.assertEqual(e['ana_pv_depois'], e['ana_pv_ajustado'])

    def test_menos_criaturas(self):
        with pymupdf.open(ROOT/'pdf/01_tabuleiro_A3.pdf') as doc:
            self.assertEqual(len(doc[0].get_image_info()), 1, 'Somente a cidade no tabuleiro')
        for nome in ['05_gabarito_por_numero', '06_tapetes_dos_algoritmos', '07_fichas_e_evidencias', '08_peoes_selos_e_dado', '10_marcadores_de_energia']:
            with pymupdf.open(ROOT/'pdf'/(nome+'.pdf')) as doc:
                self.assertTrue(all(not p.get_image_info() for p in doc), nome)
        with pymupdf.open(ROOT/'pdf/09_manual_de_regras.pdf') as doc:
            for n, pagina in enumerate(doc):
                if n in [2, 13]:
                    continue
                self.assertEqual(len(pagina.get_image_info()), 1 if n in [0, 3] else 0, f'Manual, página {n+1}')


if __name__ == '__main__':
    unittest.main(verbosity=2)
