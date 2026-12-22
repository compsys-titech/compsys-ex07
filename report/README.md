# 第7回　レポート記入ガイド

1命令の信号の流れを図で説明し，5命令（add，sub，and，or，addi）と未対応例の判定，さらに複数命令を続けたときの状態の変化を表にまとめます．

## 記録を始める

[Word雛形](ex07-report-template.docx)を教材フォルダーの外へコピーし，例えば `学籍番号_ex07_report.docx` と名前を付けてから開きます．作業用の名前は自由です．タイトル直下の学籍番号と氏名の「（記入）」をそれぞれ置き換えます．記入済みの旧雛形も，同じ内容が分かればそのまま使えます．

[必要なツール](../README.md#setup)を確認し，[取得と実行](../README.md#checkout)に従って `Makefile` がある第7回の教材フォルダーで `make check` を実行します．Windowsでは `& $makeExe check` のように呼び出します．実施日，OSとバージョン，CPU，GNU Makeのバージョン（`make --version`，Windowsでは `& $makeExe --version`），`git rev-parse HEAD` のコミットIDを記入します．コンパイラのパスとバージョンはそのときの `LOGDIR` にある `config.txt` の `CC=` と `compiler.txt` から読みます．[ログの見方](../README.md#logs)も参照してください．

**図表の作り方**　Officeの図形，作図ソフト，自分でプログラムを使って作った図，手描きの図の写真などを使えます．作図用のソフトやスクリプトを提出する必要はありません．本文から図表番号と該当する入力やIDで参照します．PDFを通常の倍率で読めるよう，行やページを必要に応じて増やしてください．空欄の行数は必要件数を表しません．

実行前に期待値を求め，保存してから実行します．自分の出力と比べ，未実行なら合否や実値を推測せず，原因を確認します．必要なログは `make clean` の前に教材の外に保存します．

次に `make examples` と `make all` を実行します．[課題A](../tasks/control_task.c)のPC（プログラムカウンタ）と制御を先に，[課題B](../tasks/processor_task.c)の1命令実行と連続実行をその後に実装します．編集は各TODOの内側だけです．補助関数は各HELPERSに置けます．[独自テスト](../tests/student_cases.c)は **STUDENT_CASESの内側だけ**を編集します．配布時の `UNFINISHED` は未完成，Bの `DEPENDENCY` はAの合格待ちです．

以下の観察は該当する関数を実装してから行います．命令メモリからの読み出しをfetch，命令の解読をdecode，1命令の処理をstep，連続実行をrunと呼びます．各行はコマンドとIDで特定します．[信号と部品の説明](../README.md#task-a)と[関数宣言](../include/compsys.h)を参照してください．

| Wordの節 | 必須の図表 | 観察に使うコマンド |
|---|---|---|
| A-1 | 図1　最小データパスと制御接続 | `make example-fetch`，`make example-decode` |
| A-2 | 表1　デコード・制御 | `make example-decode`，`make test-a` |
| B-1 | 図2　1 stepの処理順序 | `make example-step`，`make test-b` |
| B-2 | 表2　複数命令の実測トレース | `make example-run` |
| C-1 | 独自検証と考察・提出前確認 | `make test`，`make test-student` |

## A-1　図1　最小データパスと制御接続

R形式とaddiで共通の経路と入力2が切り替わる場所を描きます．PC，命令メモリ，デコード，レジスタファイル（RF）の2つの読み出しと書き戻し，選択回路（MUX），命令の演算を行うALU，PC＋4の行き先を線で結び，データ・番号・制御を区別してください．自分の関数名・変数名を線や部品に添え，本文から図1と観察IDを引用します．1図内を小図に分けても構いません．図は自作するか，配布図に自分の実装との対応を書き込みます．自作図の画像も使えます．

## A-2　表1　デコード・制御

`example-decode` のD1～D6で5命令と未対応例を確認します．同じ入力には期待欄と実測欄で同じIDを使います．機械語，opcode・funct3・funct7，番号，即値と，ALUSrc・ALUOp・書き込み候補・op・valid・最終RegWriteを記録します．命令と制御の期待，実際に返った値，合否と例を選んだ理由を区別します．雛形では同じIDで入力・期待・実測を分けています．

R形式はopcode・funct3・funct7の全ビットを比較します．D6（`0x022081b3`）と公式検査A10（`0x42218233`）は別の未対応語です．sub（`0x40218233`）も含め，どのビットが異なるかに注意します．addiの上位12ビットは符号付き即値で，このとき `Decoded.rs2` と `funct7` は0です．opcodeから得る書き込み候補と最終 `valid/reg_write/op` は別項目です．`Word` は `Signal bit[32]` を持つ構造体で `bit[0]` が最下位ビット（LSB）です．表示の `op[2:0]` とC配列の並び `{op[0],op[1],op[2]}` の向きを表に明示してください．

ログでは `opcode`・`funct7`・`imm` は16進，番号は10進です．`candidate` は書き込み候補，`RegWrite` は最終的な書き込み許可です．`example-decode` の合否は `kind` の比較なので，制御の各欄は自分で照合してください．

## B-1　図2　1 stepの処理順序

PCの更新前の値を番地として命令メモリから1語を読み，有効性を判定する位置，未対応で戻る経路，RF旧値の2読み出し，選択済み入力での演算，RF書き戻し，最後のPC更新を示します．命令の結果とPC＋4は別の値です．図2から自分の処理位置，観察ID，状態が変わる手順をたどれるようにしてください．Register・RFが返すのはその呼出しの更新前の値です．書き戻し後のrdを記録するときは，観察する時点を区別します．

## B-2　表2　複数命令の実測トレース

`example-step` のT1はx6=8から始まります．`example-run` のT1～T7は全汎用レジスタ0から始まる別の実行です．表2の4つの欄では，後者のように続けて実行した命令を同じIDで結び，旧PC，機械語，制御，ALUの入力2本，結果，書き戻し後のrdと次PCを記録します．`StepTrace.src2` はMUX選択後の入力です．期待値と実値は別欄とし，合否，選定理由，前の書き戻しをどの行が読むかを本文から表2・観察ID・関数名で示します．p.33の命令列は [観察用プログラム](../examples/program.h) にあります．横に長い表は同じIDで分割・増行できます．

<a id="student"></a>
## C-1　独自検証と考察

**有効な1命令で実値を記録する例**　`make test-student` で `check_student_step` が成功しても，通常は比較件数などが表示されるだけです．次の手順なら自分の `processor_step` が返した値も表示できます．

1. `tests/student_cases.c` の `TODO-BEGIN STUDENT_CASES` の後，`void student_cases(void)` の前に以下の表示用関数を置きます．
2. `student_cases` 内で配布例S01の呼出しを参考に，別のIDで自分の1行を追加します．追加行では `check_student_step` の代わりに `observe` を使います．引数の順はID，命令語，第1の番号と初期値，第2の番号と初期値，書き込み先の番号，期待するALU結果です．レジスタ番号は0～31，x0の値は0，同じ番号には同じ値を指定します．
3. 保存後に `make test-student` を実行します．`observe` は通常の比較を行った後，別のCPUを同じ状態からもう一度動かして表示します．[初期化](../tests/checks.c)ではPCは `0x00400000`，x1～x31は `0x10305070` に番号を足した値です．その後に指定した2本の値と先頭の命令を設定します．
4. 追加したIDの行の `src1`，`src2`，`result`，`after`，`next` は16進です．`rd` は番号，`after` は書き戻し後の値です．x0宛てでは演算結果と書き戻し後の値を区別します．期待値と実測値を比較し，検査の診断と集計も確認します．行が出なければ実行の有無と最初の診断を確認します．

```c
#include <stdio.h>
#include <inttypes.h>
static void observe(const char *id, uint32_t inst,
                    unsigned a, uint32_t x, unsigned b, uint32_t y,
                    unsigned rd, uint32_t expected)
{
    check_student_step(id, inst, a, x, b, y, rd, expected);
    if (a >= 32 || b >= 32 || rd >= 32 ||
        (!a && x) || (!b && y) || (a == b && x != y)) return;
    Processor cpu;
    StepTrace t = {0};
    seed_state(&cpu);
    cpu.rf.r[a].val = x;
    cpu.rf.r[b].val = y;
    inst_memory_set_inst(&cpu.im, INST_MEM_START, inst);
    CpuStatus status = processor_step(&cpu, &t);
    printf("%s inst=%08" PRIx32 " status=%d", id, inst, (int)status);
    if (status == CPU_OK)
        printf(" src1=%08" PRIx32 " src2=%08" PRIx32
               " result=%08" PRIx32 " rd=x%u after=%08" PRIx32
               " next=%08" PRIx32, t.src1, t.src2, t.result,
               t.decoded.rd, t.rd_after, t.pc_after);
    puts("");
}
```

この例は `CPU_OK` で戻る1命令用です．未対応や複数命令の停止を調べるときは，`processor_step` や `processor_run` の戻り値とトレースを別に確認します．

独自ケースの入力，初期状態，選んだ理由，期待値，実値，合否，対応するソース位置を記録します．x0，読み出し元と書き込み先の一致，負即値などから自分の設計を確かめる条件を選べます．有効命令がx0に書いても成功数とPCは進みます．未対応語ではその命令直前のPC・RF・両メモリを保持し，それまでの成功分は残ります．0語は未対応です．`run` は指定回数（0を含む）で余分にfetchせず，再呼出しは現在の状態から続きます．末尾の有効語を実行して回数を満たした後，次のfetchを要求したときに初めて範囲外になります．不正fetchは配布部品のADDRESS診断と終了値10で終了します．

公開テストの合格は試した入力の数値・状態についての結果です．SOURCEは編集境界を検査します．指定部品を実際につないだかは，コードと図・実測をたどって確認します．スクリーンショットは任意です．提出PDFには上記2図・2表とそれを具体的に参照する本文を入れてください．

## 提出前に確認する

図表はPDFに含め，開き直して信号線と数値，本文からの参照を確認します．作業用の原稿は手元に保管します．

<a id="zip"></a>
## ZIPの作成と提出

`学籍番号` を自分の番号に置き換え，`学籍番号_ex07_code.zip` と `学籍番号_ex07_report.pdf` をScience Tokyo LMSへ別々に提出します．第7回課題の締切日は**2027年2月5日（金）**です．時刻はScience Tokyo LMSで確認してください．

第1～6回を含む全課題をこの日までに提出してください．それ以降の提出は採点を保証しません．これはLMSで提出できなくなる日時の案内ではありません．

**ZIPに入れるのは次の3ファイルだけです．** 直下を `tasks/` と `tests/` にします．親フォルダー，Word，PDF，公式テスト，ログ，実行ファイルを含めません．

```text
tasks/control_task.c
tasks/processor_task.c
tests/student_cases.c
```

`Makefile` のある第7回の教材フォルダーで，以下のうち自分のOSに合う方法を使います．`学籍番号` は実際の番号に置き換えます．毎回，新しいフォルダーに作成し，別の空フォルダーに展開して全3件を照合します．一覧に余分なファイルや不足がなく，3件とも一致したときに，最後に表示されたパスのZIPを使ってください．

**macOS・GNU/Linux**　`zip`，`unzip` が使える場合の例です．

```sh
(
  set -e
  id=学籍番号
  work=$(mktemp -d "$HOME/ex07-XXXXXXXX")
  archive="$work/${id}_ex07_code.zip"
  set -- tasks/control_task.c tasks/processor_task.c tests/student_cases.c
  zip -X "$archive" "$@"
  unzip -Z1 "$archive"
  mkdir "$work/readback"
  unzip -q "$archive" -d "$work/readback"
  for f do
    cmp "$f" "$work/readback/$f"
    echo "OK $f"
  done
  echo "$archive"
)
```

**Windows PowerShell**　Windows付属の `tar.exe` がZIPに対応している場合の例です．

```powershell
& {
    $ErrorActionPreference = 'Stop'
    $id = '学籍番号'
    $work = New-Item -ItemType Directory -Path (Join-Path $HOME ([guid]::NewGuid().ToString()))
    $archive = Join-Path $work.FullName "${id}_ex07_code.zip"
    $files = 'tasks/control_task.c','tasks/processor_task.c','tests/student_cases.c'
    tar.exe -a -cf $archive @files
    if ($LASTEXITCODE -ne 0) { throw 'ZIP creation failed' }
    tar.exe -tf $archive
    if ($LASTEXITCODE -ne 0) { throw 'Cannot list ZIP' }
    $check = New-Item -ItemType Directory -Path (Join-Path $work.FullName 'readback')
    tar.exe -xf $archive -C $check.FullName
    if ($LASTEXITCODE -ne 0) { throw 'Cannot extract ZIP' }
    foreach ($f in $files) {
        $copy = Join-Path $check.FullName $f
        if ((Get-FileHash -LiteralPath $f).Hash -ne (Get-FileHash -LiteralPath $copy).Hash) { throw $f }
        "OK $f"
    }
    $archive
}
```
