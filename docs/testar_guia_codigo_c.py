"""Regressões do verificador: conteúdo normal, vazio e adulterações."""
import contextlib
import io
import re
import unittest
from unittest.mock import patch

import gerar_guia_codigo_c as guia


class VerificacaoGuia(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = guia.MD.read_text()

    def check(self, source):
        with contextlib.redirect_stdout(io.StringIO()):
            return guia.verify(source, write=False)

    def test_guia_completo(self):
        report = self.check(self.source)
        self.assertEqual(len(report['arquivos']),32)
        self.assertEqual(report['divergencias'],0)
        self.assertEqual(report['faltantes'],[])

    def test_vazio_recusado(self):
        with self.assertRaisesRegex(AssertionError,'Nenhuma citação'):
            self.check('')

    def test_campos_especificos_por_struct(self):
        fila = guia.structures('fila')
        self.assertIn('índice físico do primeiro elemento da fila', fila)
        self.assertNotIn('em Grafo', fila)
        self.assertNotIn('SolucaoTriagem', fila)
        self.assertIn('índice do local em que a caminhada começa', guia.structures('grafo'))
        self.assertIn('evidência usada em cada ação da solução', guia.structures('triagem'))

    def test_campo_adulterado_recusado(self):
        wrong = self.source.replace(guia.FIELDS['Fila']['inicio'], 'Campo genérico.', 1)
        with self.assertRaisesRegex(AssertionError, 'fora de contexto: fila'):
            self.check(wrong)

    def test_campo_ausente_recusado(self):
        wrong = self.source.replace('- **cap:** ' + guia.FIELDS['Fila']['cap'], '', 1)
        with self.assertRaisesRegex(AssertionError, 'fora de contexto: fila'):
            self.check(wrong)

    def test_metadado_ausente_recusado(self):
        with patch.dict(guia.FIELDS, {'Fila': {}}):
            with self.assertRaisesRegex(ValueError, 'Campo sem explicação: Fila.itens'):
                guia.structures('fila')

    def test_referencia_cruzada_indevida_recusada(self):
        original = guia.FIELDS['Fila']['inicio']
        wrong = original + ' Também é a origem em Grafo.'
        with patch.dict(guia.FIELDS['Fila'], {'inicio': wrong}):
            with self.assertRaisesRegex(AssertionError, 'Referência cruzada indevida: Fila.inicio'):
                self.check(self.source.replace(original, wrong, 1))

    def test_referencia_ao_tipo_do_campo_permitida(self):
        original = guia.FIELDS['Lote']['itens']
        correct = original + ' Cada elemento tem tipo Registro.'
        with patch.dict(guia.FIELDS['Lote'], {'itens': correct}):
            report = self.check(self.source.replace(original, correct, 1))
            self.assertIn('Lote.itens -> Registro', report['editorial']['referencias_cruzadas_justificadas'])

    def test_palavra_colada_recusada(self):
        with self.assertRaisesRegex(AssertionError, 'Palavras coladas fora de código'):
            self.check(self.source + '\nEntrar50 agora força cópia.\n')

    def test_identificadores_e_codigo_nao_sao_palavras_coladas(self):
        report = self.check(self.source + '\n```text\nEntrar50\n```\n')
        self.assertEqual(report['editorial']['palavras_coladas'], [])
        self.assertIn('web_f1_sort', report['editorial']['identificadores_tecnicos'])

    def test_exemplo_fila_exibe_estados_em_passos(self):
        steps = re.findall(r'^- \*\*Passo [1-7].*$', self.source, re.M)
        self.assertEqual(len(steps), 7)
        for step in steps:
            for field in ('inicio vale', 'n vale', 'cap vale'):
                self.assertIn(field, step)
            self.assertIn('[', step)

    def test_codigo_adulterado_recusado(self):
        wrong = self.source.replace('typedef struct { unsigned long estado; } Aleatorio;',
                                    'typedef struct { int estado; } Aleatorio;',1)
        with self.assertRaisesRegex(AssertionError,'Divergência'):
            self.check(wrong)

    def test_intervalo_invalido_recusado(self):
        wrong = self.source.replace('fonte:src/aleatorio.h:7:7','fonte:src/aleatorio.h:0:7',1)
        with self.assertRaisesRegex(AssertionError,'Intervalo inválido'):
            self.check(wrong)

    def test_api_ausente_recusada(self):
        wrong = self.source.replace('### aleatorio_iniciar\n','### função retirada\n',1)
        with self.assertRaisesRegex(AssertionError,'API ausente'):
            self.check(wrong)

    def test_codigo_sem_marcador_recusado(self):
        wrong = re.sub(r'<!-- fonte:[^>]+ -->\n','',self.source,count=1)
        with self.assertRaisesRegex(AssertionError,'Código C sem marcador'):
            self.check(wrong)

    def test_parser_ignora_chaves_em_string_e_comentario(self):
        text = 'int f(void) { puts("}"); /* { */ return 1; }'
        masked = guia.mask(text)
        self.assertEqual(masked.count('{'),1)
        self.assertEqual(masked.count('}'),1)
        self.assertEqual(len(masked),len(text))


if __name__=='__main__':
    unittest.main()
