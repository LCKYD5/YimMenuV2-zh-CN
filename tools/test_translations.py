"""Run with python tools/test_translations.py from the project directory."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

CHECK = Path(__file__).with_name('check_translations.py')

class TranslationTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        (self.folder / 'src').mkdir()
        self.pack = self.folder / 'default.json'
        self.pack.write_text(json.dumps({
            'Self': '自身', 'Settings': '设置', 'FPS: %d': '帧数 %d', 'Join##rid': '加入##rid'
        }, ensure_ascii=False), encoding='utf-8')

    def audit(self, *arguments, expected=0):
        result = subprocess.run([sys.executable, str(CHECK), '--root', str(self.folder),
                                 '--pack', str(self.pack), '--out', str(self.folder), '--strict', *arguments],
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)

    def read(self, name):
        return json.loads((self.folder / name).read_text(encoding='utf-8'))

    def test_upstream_changes(self):
        (self.folder / 'src' / 'Screen.cpp').write_text(
            'ImGui::Button("New button");\n'
            'static BoolCommand option{"testid", "New option", "New description"};\n'
            'ImGui::TextUnformatted(I18n::Text("New label"));\n', encoding='utf-8')
        self.audit(expected=1)
        report = self.read('report.json')
        self.assertEqual(set(report['missing']), {'New option', 'New description', 'New label'})
        self.assertIn('New button', report['review'])

    def test_widget_label_keys_are_not_translations(self):
        (self.folder / 'src' / 'Screen.cpp').write_text(
            'ImGui::Button(I18n::Label("Self", "cmd:self").c_str());\n'
            'ImGui::InputTextWithHint(I18n::Label("Filter").c_str(), I18n::Text("Hint"), buf);\n'
            'auto title = I18n::FormatLabel("{} Hotkey", "hotkey:cmd", name);\n',
            encoding='utf-8')
        self.audit(expected=1)
        self.assertEqual(set(self.read('report.json')['missing']), {'Filter', 'Hint', '{} Hotkey'})

    def test_context_titles(self):
        (self.folder / 'src' / 'Screen.cpp').write_text(
            'auto group = std::make_shared<Group>(I18n::Title{"Self.Main.Globals", "Globals"});\n'
            'auto tab = std::make_unique<Category>(I18n::Title{"Debug.Globals", "Globals"});\n',
            encoding='utf-8')
        self.pack.write_text('{"Globals":"全局变量","Debug.Globals":"全局变量"}', encoding='utf-8')
        self.audit(expected=1)
        self.assertEqual(self.read('report.json')['locations'], {'Self.Main.Globals':['src/Screen.cpp:1']})
        self.pack.write_text('{"Globals":"全局变量","Debug.Globals":"全局变量","Self.Main.Globals":"基础属性"}',
                             encoding='utf-8')
        edits = self.folder / 'edits.json'
        edits.write_text('{"Globals":"旧标题","Self.Main.Globals":"我的属性"}', encoding='utf-8')
        self.audit('--merge', str(edits))
        self.assertEqual(self.read('merged.json'), {
            'Globals':'旧标题', 'Self.Main.Globals':'我的属性', 'Debug.Globals':'全局变量'})

    def test_merge(self):
        edits = self.folder / 'edits.json'
        old = self.folder / 'old.json'
        edits.write_text('{"Self":"我的角色","Settings":"旧值","Obsolete":"旧词"}', encoding='utf-8')
        old.write_text('{"Self":"自身","Settings":"旧值"}', encoding='utf-8')
        self.audit('--merge', str(edits), '--baseline', str(old))
        self.assertEqual(self.read('merged.json')['Self'], '我的角色')
        self.assertEqual(self.read('merged.json')['Settings'], '设置')
        self.assertEqual(self.read('unmatched.json'), {'Obsolete':'旧词'})

    def test_hidden_ids(self):
        translations = {
            'Join##rid': '加入', 'Join##session': '加入##session',
            'Tab###custom': '标签', 'At##{}{}': '位置', '{} TEX [0,{}]##2': '{} 纹理 [0,{}]'
        }
        self.pack.write_text(json.dumps(translations), encoding='utf-8')
        self.audit()
        self.assertEqual(self.read('default.json'), translations)
        translations.update({'Join##rid': 'Join', 'At##{}{}': 'At'})
        self.pack.write_text(json.dumps(translations), encoding='utf-8')
        self.audit(expected=1)
        self.assertEqual(set(self.read('report.json')['missing']), {'Join##rid', 'At##{}{}'})

    def test_hidden_id_baseline(self):
        edits = self.folder / 'edits.json'
        old = self.folder / 'old.json'
        old.write_text('{"Join##rid":"旧译##rid","Tab###custom":"标签"}', encoding='utf-8')
        edits.write_text('{"Join##rid":"旧译","Tab###custom":"标签###custom"}', encoding='utf-8')
        self.audit('--merge', str(edits), '--baseline', str(old))
        self.assertEqual(self.read('merged.json')['Join##rid'], '加入##rid')
        self.assertEqual(self.read('unmatched.json'), {})
        edits.write_text('{"Join##rid":"我的译文"}', encoding='utf-8')
        self.audit('--merge', str(edits), '--baseline', str(old))
        self.assertEqual(self.read('merged.json')['Join##rid'], '我的译文')

    def test_bad_hidden_ids(self):
        bad = {'Join##rid':'加入##session', 'Save':'保存##injected', 'Tab###custom':'标签##custom',
               'At##{}{}':'位置{}', 'Name {}##slot':'名称', '##hidden':'显示', 'Edit##row':'编辑#',
               'Cancel##button':'##button'}
        self.pack.write_text(json.dumps(bad), encoding='utf-8')
        self.audit(expected=1)
        self.assertEqual(set(self.read('report.json')['invalid']), set(bad))

    def test_invalid(self):
        edits = self.folder / 'bad.json'
        edits.write_text('{"FPS: %d":"%n","Join##rid":"加入"}', encoding='utf-8')
        self.audit('--merge', str(edits), expected=1)
        self.assertIn('FPS: %d', self.read('report.json')['invalid'])
        self.assertNotIn('Join##rid', self.read('report.json')['invalid'])
        edits.write_text('{"Self":"A","Self":"B"}', encoding='utf-8')
        self.audit('--merge', str(edits), expected=2)

if __name__ == '__main__':
    unittest.main()
