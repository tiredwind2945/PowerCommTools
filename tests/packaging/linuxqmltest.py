import importlib.util
from pathlib import Path
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("linuxqmlimports", ROOT / "packaging/linuxqmlimports.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class QmlPackagingTest(unittest.TestCase):
    def test_runtime_modules_are_copied_and_product_modules_ignored(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            qml = root / "qt/qml"
            scanner = root / "qt/bin/qmlimportscanner"
            source = root / "source"
            scanner.parent.mkdir(parents=True)
            scanner.touch()
            source.mkdir()
            (source / "Main.qml").write_text("import QtQuick\nimport PowerComm.IEC104\n", encoding="utf-8")
            records = []
            for name in ("QtQuick", "QtQuick.Controls", "QtQuick.Controls.Basic"):
                path = qml.joinpath(*name.split("."))
                path.mkdir(parents=True, exist_ok=True)
                (path / "qmldir").write_text("module " + name, encoding="utf-8")
                records.append(dict(type="module", name=name, path=str(path)))
            records.append(dict(type="module", name="PowerComm.IEC104"))
            args = SimpleNamespace(qt_prefix=str(root / "qt"), qt_qml=str(qml),
                                   destination=str(root / "out"), scanner=str(scanner), qml_root=[str(source)])
            import json
            result = SimpleNamespace(returncode=0, stdout=json.dumps(records), stderr="")
            with patch.object(module.subprocess, "run", return_value=result):
                module.deploy(args)
                self.assertTrue((root / "out/QtQuick/Controls/Basic/qmldir").is_file())
                records.pop(0)
                result.stdout = json.dumps(records)
                with self.assertRaisesRegex(ValueError, "缺少实际使用的 QML 模块"):
                    module.deploy(args)


if __name__ == "__main__":
    unittest.main()
