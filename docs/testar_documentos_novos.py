"""Regressões dos validadores dos documentos infantil e de transparência."""
from pathlib import Path
import unittest

from gerar_explicacao_para_criancas import conferir_trechos
from gerar_relatorio_uso_ia import verificar_paginas, verificar_redacao


HERE = Path(__file__).resolve().parent


class TrechosInfantis(unittest.TestCase):
    def test_trechos_reais(self):
        referencias = conferir_trechos((HERE / 'explicacao_para_criancas.md').read_text())
        self.assertEqual(len(referencias), 18)
        self.assertTrue(all(inicio > 0 and fim >= inicio for _, inicio, fim in referencias))

    def test_sem_trechos(self):
        with self.assertRaisesRegex(ValueError, 'Nenhum trecho'):
            conferir_trechos('')

    def test_trecho_alterado(self):
        with self.assertRaisesRegex(ValueError, 'Trecho não literal'):
            conferir_trechos('```c src/main.c\nreturn funcao_inexistente();\n```')


class RedacaoRelatorio(unittest.TestCase):
    def setUp(self):
        self.markdown = (HERE / 'relatorio_uso_ia.md').read_text()

    def test_relatorio_atual(self):
        verificar_redacao(self.markdown)

    def test_vazio(self):
        with self.assertRaisesRegex(ValueError, 'Declaração do aluno incompleta'):
            verificar_redacao('')

    def test_erro_ortografico(self):
        with self.assertRaisesRegex(ValueError, 'erro de português'):
            verificar_redacao(self.markdown + '\n' + 'fa' + 'ca tudo')

    def test_sem_atribuicao_ao_relato(self):
        with self.assertRaisesRegex(ValueError, 'Declaração do aluno incompleta'):
            verificar_redacao(self.markdown.replace('segundo o relato do aluno', ''))

    def test_limites_de_paginas(self):
        for quantidade in [3, 4, 5]:
            verificar_paginas(quantidade)
        for quantidade in [0, 2, 6, 14]:
            with self.subTest(quantidade=quantidade):
                with self.assertRaisesRegex(ValueError, '3 a 5 páginas'):
                    verificar_paginas(quantidade)

    def test_fonte_curto_sem_secoes_antigas(self):
        verificar_paginas(len(self.markdown.split('<!-- pagina -->')))
        self.assertNotIn('|', self.markdown)
        self.assertNotIn('Linha do tempo', self.markdown)

    def test_sem_atribuicao_dos_testes(self):
        with self.assertRaisesRegex(ValueError, 'Declaração do aluno incompleta'):
            verificar_redacao(self.markdown.replace('Os testes automatizados foram escritos e executados pela IA.', ''))

    def test_sem_validacao_manual(self):
        with self.assertRaisesRegex(ValueError, 'Declaração do aluno incompleta'):
            verificar_redacao(self.markdown.replace('Estou validando manualmente os códigos em C, lendo os módulos e conferindo o funcionamento com a ajuda das explicações e do guia do código.', ''))

    def test_sem_atividade_em_andamento(self):
        with self.assertRaisesRegex(ValueError, 'Declaração do aluno incompleta'):
            verificar_redacao(self.markdown.replace('A validação manual está em andamento.', ''))


if __name__ == '__main__':
    unittest.main()
