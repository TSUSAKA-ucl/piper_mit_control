import os
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from ament_index_python.packages import get_package_share_path


def detect_package_name(caller_file: str | None = None) -> str:
    """呼び出し元スクリプトのパスから自身のROS 2パッケージ名を自動判定する"""
    target_file = caller_file or sys.argv[0]

    # 1. ros2 run 経由の場合: .../lib/<package_name>/<script.py> から取得
    abs_path = os.path.abspath(target_file)
    parent_dir = os.path.dirname(abs_path)
    if os.path.basename(os.path.dirname(parent_dir)) == 'lib':
        return os.path.basename(parent_dir)

    # 2. 直接実行された場合のフォールバック: 上位ディレクトリの package.xml から取得
    curr_dir = os.path.dirname(os.path.realpath(target_file))
    while curr_dir != os.path.dirname(curr_dir):
        pkg_xml = os.path.join(curr_dir, 'package.xml')
        if os.path.isfile(pkg_xml):
            tree = ET.parse(pkg_xml)
            name_elem = tree.getroot().find('name')
            if name_elem is not None and name_elem.text:
                return name_elem.text.strip()
        curr_dir = os.path.dirname(curr_dir)

    raise RuntimeError('ROS 2パッケージ名を自動判定できませんでした。')


def resolve_file_path(
    file_arg: str,
    package_name: str | None = None,
    caller_file: str | None = None,
) -> str:
    """
    以下の優先順位でファイルを探索し、解決したフルパスを返す。
    1. フルパス または カレントディレクトリからの相対パス
    2. パッケージの share/<package_name>/ からの相対パス
    """
    candidate = Path(file_arg)

    # 1. フルパス または カレントディレクトリからの相対パス
    if candidate.is_file():
        return str(candidate.resolve())

    # 2. パッケージの share ディレクトリ内を探索
    pkg = package_name or detect_package_name(caller_file)
    try:
        pkg_candidate = get_package_share_path(pkg) / candidate
        if pkg_candidate.is_file():
            return str(pkg_candidate.resolve())
    except Exception:
        pass

    raise FileNotFoundError(
        f"ファイルが見つかりません: '{file_arg}'\n"
        f"（フルパス、カレントディレクトリからの相対パス、または '{pkg}' の share ディレクトリ内のパスを確認してください）"
    )
