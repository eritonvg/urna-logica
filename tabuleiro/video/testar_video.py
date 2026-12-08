"""Regressões locais de legenda; não acessam a rede nem sintetizam áudio."""
import json
import re
import unittest

import gerar_video as v


def palavras(textos):
    return [dict(text=t, offset=i*5_000_000, duration=4_000_000) for i, t in enumerate(textos)]


class Legendas(unittest.TestCase):
    def test_frases_e_pontuacao(self):
        fala = 'Raiz dois, um à esquerda, três à direita. Ficou equilibrada! Acertar dá selo AVL.'
        cues = v.segmentar_legendas(fala, palavras(re.sub(r'[,!.]', '', fala).split()))
        self.assertEqual([c[2] for c in cues], [
            'Raiz dois, um à esquerda, três à direita.', 'Ficou equilibrada!', 'Acertar dá selo AVL.'])

    def test_grupo_numerico(self):
        cues = v.segmentar_legendas('Total: 5 comparações. Ana tem 16 PV.',
                                   palavras(['Total', '5 comparações', 'Ana', 'tem', '16 PV']))
        self.assertEqual([c[2] for c in cues], ['Total: 5 comparações.', 'Ana tem 16 PV.'])
        self.assertEqual(cues[0][:2], (0, .9))

    def test_vazio(self):
        self.assertEqual(v.segmentar_legendas('', []), [])

    def test_alinhamento_incorreto(self):
        for fala, pp in [('Ana vence.', []), ('Ana vence.', palavras(['Beto', 'vence'])), ('', palavras(['Ana']))]:
            with self.assertRaises(ValueError):v.segmentar_legendas(fala, pp)

    def test_longa_com_pausas(self):
        fala = 'O jogador prepara com muito cuidado as quatro fichas, depois narra cada comparação com calma e confere o resultado final.'
        cues = v.segmentar_legendas(fala, palavras(re.sub(r'[,\.]', '', fala).split()))
        self.assertGreater(len(cues), 1)
        self.assertEqual(' '.join(c[2] for c in cues), fala)
        for _, _, texto in cues:
            self.assertLessEqual(len(v.linhas_legenda(texto)), 2)
            self.assertTrue(all(len(linha) <= 42 for linha in v.linhas_legenda(texto)))

    def test_roteiro_completo_com_cache_real(self):
        for i, cena in enumerate(v.roteiro()):
            meta = json.loads((v.ROOT/'audio'/f'{i:02}.json').read_text())
            cues = v.segmentar_legendas(cena['fala'], meta['palavras'])
            self.assertEqual(' '.join(c[2] for c in cues), cena['fala'])
            for start, end, texto in cues:
                self.assertLess(start, end)
                self.assertLessEqual(len(v.linhas_legenda(texto)), 2)
                self.assertTrue(all(len(linha) <= 42 for linha in v.linhas_legenda(texto)))
                self.assertIsNone(re.search(r'[.!?]\s+\S', texto))


if __name__ == '__main__':unittest.main(verbosity=2)
