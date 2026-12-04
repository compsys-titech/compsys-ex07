# 計算機システム（演習）2026年度　第7回

第4回で読んだ機械語を，第5回のALUと第6回のレジスタ・メモリが処理できる信号に変換します．最終回の目標は，命令の取得から書き戻し，次のPCへの更新までをつなぎ，動いた理由を自分の図とトレースで説明することです．対象は **add・sub・and・or・addi** の5命令です．

## 取得と最初の確認

```sh
git clone https://github.com/compsys-titech/compsys-ex07.git
cd compsys-ex07
make check
make examples
make all
make test
```

最初の3ターゲットは配布直後に成功します．最後の `make test` では，Aの `UNFINISHED` と，それを待つBの `DEPENDENCY` が出ます．Aの実装を始めてください．実行はすべてリポジトリの直下から行います．作業途中で教材を更新するときは `git status` で自分の変更を確認し，変更を保存した上で `git pull --ff-only` を使います．

### 必要な環境

Git，GNU Make 3.81以降，C17のプログラムをこのPC向けにコンパイル・リンク・実行できるコンパイラを使います．シミュレータ本体をホスト上で実行します．過去の課題ファイルや外部ライブラリの用意は不要です．

|環境|準備・確認|
|---|---|
|macOS|Command Line Tools または Xcode の `clang --version` と `make --version` を確認し，`make check`．|
|GNU/Linux|ホスト向け `cc --version` と `make --version` を確認し，`make check`．導入済みのGCCは `make CC=gcc check` で明示可能．|
|Windows x64|PowerShell 5.1以降，ホスト用MinGW-w64 GCCとGNU Makeを使用．授業用ツールの実際の配置に合わせ，以下の2変数を設定する．|

```powershell
$env:CC = (Get-Command gcc.exe -CommandType Application).Source
$makeExe = (Get-Command mingw32-make.exe -CommandType Application).Source
& $makeExe check
& $makeExe examples
& $makeExe all
& $makeExe test
```

PATHにない場合は，それぞれに実在する `gcc.exe` と `mingw32-make.exe` のフルパスを指定します．手元の `make.exe` がGNU Makeならそちらも使えます．コンパイラを明示すると，見つからない場合は `ENV` になります．`CC` は実行ファイル1個，`CFLAGS` と `LDFLAGS` は空白で区切ったフラグです．環境設定を恒久的に変更する必要はありません．

**確認済み環境**　macOS 27.2.1／Apple M4（arm64）・GNU Make 3.81では，Apple Clang 21で正解・別解の `-O0`・`-O2` とASan＋UBSanを確認しました．準備時のClang 17は併用Sanitizerの起動を確認できていません．

Debian GNU/Linux 13.6（trixie，x86_64，AMD EPYC 9V74），GCC 14.2.0（Debian 14.2.0-19），GNU Make 4.4.1でも独立に検証しました．[検証した技術基盤](https://github.com/compsys-titech/compsys-ex07/commit/3d3062abcc22938e6f57a336b243607193246ba1)の正解・別解は両最適化とASan＋UBSanで11ターゲットを通過しました．標準の学生ケースS01のみを含む完成版では，制御検査が81ケース・1,359比較，`make test-a` が128ケース・3,998比較，`make test-student` が158ケース・70,791比較です．独自ケースを加えると件数は変わります．Windows x64と西8実習室は実機確認待ちです．

## 配布部品と編集範囲

|ファイル|役割|
|---|---|
|[統合ヘッダー](include/compsys.h)|型，配布部品，課題関数，トレースの正式な宣言．|
|[src/](src/)|`gates.c`・`mux.c`・`adder.c`・`alu.c`・`word.c` はゲート，選択器，全加算器，ALU，Word変換．`registers.c`・`memory.c`・`register_support.c`・`memory_support.c` は記憶部品・初期化・検査．`processor_support.c` は全体の初期化，番号変換，32本のMUX，命令名表示．すべて完成部品．|
|[tasks/control_task.c](tasks/control_task.c)|**編集する．課題A** のPC接続とデコード・制御．|
|[tasks/processor_task.c](tasks/processor_task.c)|**編集する．課題B** のstepとrun．Aの出力を使う．|
|[tests/student_cases.c](tests/student_cases.c)|**STUDENT_CASESの指定TODO内だけを編集**し，自分の検査を `student_cases` に追加する．|
|[examples/observe.c](examples/observe.c)・[7命令の入力](examples/program.h)|Fetch・Decode・step・runの観察．課題関数を実際に呼ぶ．|
|[tests/](tests/)|公式の部品・A・B・fetch異常の検査，学生検査の呼出し，初期配布状態との照合．|
|[Makefile](Makefile)・[tools/](tools/)|コンパイラ確認，ビルド，実行時間・出力・終了状態の監視．|

3編集ファイルの `/* TODO-BEGIN ... */` と `/* TODO-END ... */` の間を書き換えます．関数の宣言とマーカーは維持してください．A・Bのファイル先頭の `A_HELPERS`／`B_HELPERS` に `static` 補助関数を定義できます．学生の検査とその補助関数は `STUDENT_CASES` 内に置きます．領域内の変数名・コメント・改行は自由で，CRLFも受け付けます．配布ヘッダー・完成部品・公式テスト・runnerは編集対象外です．

## データと部品の契約

`Signal` は `bool`．`Word` は `Signal bit[32]` を持つ構造体で，`bit[0]` がLSBです．`Word` と `uint32_t` の変換には `word_set_value` と `word_get_value` を使います．保持値・番地・機械語は `uint32_t` で，`sizeof(Word)` を4と決め打ちしません．

`Processor` は `pc`（Register），`rf`（RegisterFile），`im`（InstMemory），`dm`（DataMemory）を保持します．`processor_init(&cpu)` で全体をゼロにし，PCを `INST_MEM_START` にします．その後，`inst_memory_set_inst` で命令を登録し，必要な初期値を `register_set_value` で設定します．x0は0を保ちます．今回の5命令ではDMは読み書きしません．

|部品|呼出しの意味|
|---|---|
|`register_run(reg, wctl, wdata, &old)`|更新前の値を返し，許可時に値を更新．|
|`register_file_run(rf, write, r1, r2, rd, wdata, &a, &b)`|3番号は `Signal[5]`，添字0がLSB．2読み出しとも，その呼出しの書き込み前の値．書き込み許可時もx0は0．|
|`inst_memory_run(im, address, &inst)`|検査したバイト番地から1語を読む．命令領域は `0x00400000..0x00400ffc`，データ領域は `0x10010000..0x10010ffc`（各1024語の先頭番地）．1語4バイト．|
|`mux_word(low, high, select)`|32個の `mux2` を接続．0でlow，1でhighを選択する．|
|`alu32(op, a, b, &s)`|`const Signal op[3]` と2本のWordを受け，32ビット結果を別のWordへ出す．|

## 課題A　PCとデコード・制御

`Word pc_read(Register *pc)` は旧値を読み，`Word pc_plus4(Word current)` はADD制御のALUで次番地を計算します．両方ともPCを保持します．`void pc_write(Register *pc, Word next)` は `register_run` でその値を書き込みます．

`Decoded decode_instruction(uint32_t inst)` は毎回すべてのフィールドを確定して返します．`opcode=[6:0]`，`rd=[11:7]`，`funct3=[14:12]`，`rs1=[19:15]`．opcodeが `0x13` の場合は `imm=[31:20]` を32ビットに符号拡張し，`rs2=funct7=0` とします．それ以外は `rs2=[24:20]`，`funct7=[31:25]`，`imm=0`．I即値 `000/7ff/800/fff` は順に `00000000/000007ff/fffff800/ffffffff` になります．

|命令|opcode|funct3|funct7|ALUSrc|ALUOp[1:0]|op[2:0]|C配列 {op[0],op[1],op[2]}|
|---|---|---|---|---:|---|---|---|
|add|0110011|000|0000000|0|10|010|{0,1,0}|
|sub|0110011|000|0100000|0|10|110|{0,1,1}|
|and|0110011|111|0000000|0|10|000|{0,0,0}|
|or|0110011|110|0000000|0|10|001|{1,0,0}|
|addi|0010011|000|上位12ビット全体が即値|1|00|010|{0,1,0}|

メイン制御はopcodeごとに `alu_src`・`alu_op[2]`・`write_candidate` を設定します．R形式候補は `0,10,1`，I形式候補は `1,00,1`，その他は `0,00,0`．最終段は表の条件を全ビットで照合し，`kind`・`valid`・`reg_write`・`op[3]` を決めます．未対応なら `INS_UNSUPPORTED`，`valid=reg_write=0`，`op=000`．このときもメイン制御は当該opcodeの候補値を返します．命令語全体の固定値照合では，レジスタ番号・即値が変わった入力を扱えません．

マスク，符号なしシフト，比較，分岐，ループ，初期化，観察，期待値計算を使えます．シフト数を型の幅未満にし，負数の右シフトや符号付き整数のオーバーフローへの依存を避けてください．

## 課題B　1命令の実行と停止

`CpuStatus processor_step(Processor *cpu, StepTrace *trace)` は，書き込み可能なトレース1個を受けます．旧PCでfetchし，有効性を確認してからRFを書き込み無効で読み，別のWordに旧入力2本を確保します．ALUSrcに従ってMUXで入力2を選び，命令結果とPC＋4を別々のWordに計算します．RFの書き戻し，PC更新の順に確定してください．RFの2出力は別々の格納先とし，未使用のwdata等も初期化します．

`StepTrace` の `pc_before, inst, decoded, src1, src2, result, rd_after, pc_after` に実測値を記録します．`src2` は選択済みALU入力です．`rd_after` は書き込み後に読み直すか観察用getterから取得します．未対応なら `CPU_UNSUPPORTED` を返し，前後PCは同じ，未使用の `src1, src2, result, rd_after` は0とします．成功時の戻り値は `CPU_OK` です．

`RunResult processor_run(Processor *cpu, size_t count, TraceSink sink, void *context)` は成功した `count` 命令で止めます．`completed` はこの呼出しの成功数，`reason` は回数完了の `CPU_OK` または未対応の `CPU_UNSUPPORTED`．`sink(const StepTrace *, void *)` は各試行が戻った直後に1回呼び，未対応の試行も通知します．`NULL` なら通知を省略します．トレースを後で使う場合はコールバック内でコピーします．

|場面|PC・状態・停止|
|---|---|
|count=0，または指定回数完了|次命令をfetchせず正常終了．再呼出しは現在の状態から継続．他のProcessorと状態を共有しない．|
|未対応命令（例 `0x00000000`）|その命令の直前のPC，全レジスタ，両メモリを保持．成功済みの命令の効果は残る．0語も未対応として停止する．|
|`rd=x0`，`addi x0,x0,0`|有効命令として実行・計数．x0は0のまま，PCは4進む．|
|最終語 `0x00400ffc`|その命令で指定回数を満たせば，PC=`0x00401000` で正常終了．次のfetch要求で初めて範囲外．|
|下限未満・不整列・上限外fetch|配布部品が `[ADDRESS]` 診断を出して `exit(10)`．step/runには戻らずトレース通知もない．|

この整列・停止規約は教材のメモリモデルのものです．他のRISC-V実行環境や，教材で未対応の命令のISA上の扱いは別途仕様を参照します．実行経路にはPCのRegister，InstMemory，RF，MUX，ALUを実際に接続します．初期化・観察でのgetter/setter，検査側での要素比較は使用できます．手動の構成確認では各部品へ実際に何を入力し，どの出力を使ったかをたどります．

## コマンドと配布直後の結果

数値は「runner／GNU Make」の順です．macOS・GNU/Linuxでは `sh tools/run.sh test-a`，Windowsでは `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/run.ps1 test-a` のようにrunnerを直接呼べます．POSIXシェルでは直後の `echo $?`，PowerShellでは `$LASTEXITCODE` で終了値を確認できます．

|makeターゲット|内容|配布直後|
|---|---|---|
|無引数，`help`，`clean`|ヘルプまたは実行用ディレクトリの清掃．コンパイラ不要．|0／0|
|`check`|ホスト用C17をcompile/link/run．終了行 `RESULT check PASS`．|0／0|
|`examples`|完成配布部品のみをビルドし，ALUの結果とレジスタの更新前後を表示して部品を検査．|0／0|
|`all`|部品例題を検査し，未完成課題を含む全観察・検査の入口をビルド．|0／0|
|`test-a`|部品とAのPC・デコード・制御．|3／2|
|`test-b`|部品とAを確認してからBのstep/run・不正fetch．|9／2（A待ち）|
|`test`，`test-student`|A/Bの結果または依存状態を表示．後者は両者の合格後に学生追加例も実行．|9／2|
|`example-fetch`，`example-decode`|PC接続／デコードの観察．各々が使うA関数が必要．|3／2|
|`example-step`，`example-run`|Aの合格後，Bを使って1命令／連続実行を観察．|9／2（A待ち）|

正しく完成すると全ターゲットが0／0になります．Aのみ完成した状態の `test-b` はBスタブの3／2です．テストが参照解答へ差し替わることはありません．`LOGDIR=build/run-...` にコマンドごとの `.stdout`・`.stderr`・`.meta` が残ります．`.meta` の `raw_exit` は子の生の終了値，`runner_exit` は監視判定です．テストの集約終了値は最後の `SUMMARY` とプロセスの終了値で確認します．`make clean` は自分の作業ディレクトリで他の検査が終わってから使います．

|runner値|読み方|
|---:|---|
|0|正常．期待した診断・終了値を検証した異常系も検査としては成功．|
|2，4|環境不良（コンパイラ・probeなど），または教材のコンパイル／リンク失敗．|
|3，5|実行されたスタブが未完成，または数値・状態・トレースの不一致．|
|6，7|制限時間超過，または異常終了・出力上限・最終RESULT欠落など．|
|8，9|SOURCE（保護ファイル・編集境界），または依存未充足・統合検査不合格．|

標準の制限は実行20秒，ビルド120秒，出力1 MiBです．`EX07_RUN_TIMEOUT`，`EX07_BUILD_TIMEOUT`，`EX07_OUTPUT_LIMIT` で実行単位に指定できます．ログの `[UNFINISHED] starter region` は指定TODO内が配布時のままであることを示します．配布部品だけの成功・失敗は末尾の結果で確認してください．`COUNTS` のケースは入力・状態遷移の数，比較はフィールドや配列要素を照合した回数です．公式テストの数値合格，SOURCEの境界確認，指定部品の手動構成判定はそれぞれ記録します．

## 例題で観察する

各観察ターゲットは [observe.c](examples/observe.c) を使います．`example-fetch` はp.10–14の3語について `F1..F3` に旧PC・添字・取得語・次PCを出します．`example-decode` はp.15–23の観察で，`D1..D6` に命令語・番号・即値・制御・validを出します．`example-step` はp.24の `addi x5,x6,-1` をx6=8から1命令実行します．`example-run` は初期レジスタをすべて0にし，以下のp.33の命令列で `T1..T7` を出します．観察値は学生の課題関数から取得します．

|ID|機械語|命令|書き戻しの期待値|
|---|---|---|---|
|T1|00500093|addi x1,x0,5|x1=5|
|T2|00300113|addi x2,x0,3|x2=3|
|T3|002081b3|add x3,x1,x2|x3=8|
|T4|40218233|sub x4,x3,x2|x4=5|
|T5|0041f2b3|and x5,x3,x4|x5=0|
|T6|00226333|or x6,x4,x2|x6=7|
|T7|fff30313|addi x6,x6,-1|x6=6|

PCの期待値は `0x00400000` から `0x0040001c`，x7は0です．`T` 行で旧PC・機械語・選択済み入力・制御・ALU結果・書き戻し後rd・次PCを照合してください．学生追加検査には配布例 `S01` があります．別の命令・入力・期待結果に独自IDを付け，`check_student_step` に機械語，最大2本の初期レジスタ番号と値，書き込み先，期待ALU結果を渡します．検査ごとに状態は独立です．

## レポートと提出

[正式なレポート記入ガイド](report/README.md)に沿って，[学生用の空欄Word](report/ex07-report-template.docx)を教材の外へコピーし，タイトル直下に学籍番号と氏名を記入します．A-1は図1，A-2は表1，B-1は図2，B-2は表2，C-1は独自検証・考察です．

- **図1**　R形式とaddiの最小データパス・制御接続．部品，各信号，PC＋4の経路に自分の関数名・変数名を書き込みます．
- **図2**　1stepの処理順序．旧値を読む位置，未対応で止まる位置，RFの書き戻しとPC更新の順を示します．
- **表1**　5命令と未対応例の機械語，抽出フィールド，即値，制御，実際の命令判定を照合します．
- **表2**　自分の複数命令の実測トレース．PC前後・機械語・実際に使った入力・制御・ALU結果・書き戻し後状態・期待値・実値・合否・選定理由を記録します．

図は自作するか，配布図に自分の実装との対応を追記してください．図表番号と同じ観察IDで本文，コード，実測行を結びます．横長の表は同じIDのまま分割できます．スクリーンショットは任意です．必須の2図・2表を作成し，PDFで文字と信号線が読めることを確認してください．

提出は **学籍番号_ex07_code.zip** と **学籍番号_ex07_report.pdf** の2点です．Science Tokyo LMSへ提出します．第7回課題の締切：Science Tokyo LMSで通知．同名の既存ZIPは別名で保管し，新規ZIPを作ります．空の展開先で内容を確認してください．リポジトリ直下で実行し，`学籍番号` を実際の番号に置き換えます．

```sh
zip ../学籍番号_ex07_code.zip tasks/control_task.c tasks/processor_task.c tests/student_cases.c
unzip -l ../学籍番号_ex07_code.zip
unzip ../学籍番号_ex07_code.zip -d ../提出確認
cmp tasks/control_task.c ../提出確認/tasks/control_task.c
cmp tasks/processor_task.c ../提出確認/tasks/processor_task.c
cmp tests/student_cases.c ../提出確認/tests/student_cases.c
```

Windowsではリポジトリ直下からWindows標準の `tar.exe` がZIP作成に対応していることを確認して，以下を使えます．

```powershell
tar.exe -a -cf ..\学籍番号_ex07_code.zip tasks/control_task.c tasks/processor_task.c tests/student_cases.c
tar.exe -tf ..\学籍番号_ex07_code.zip
New-Item -ItemType Directory ..\提出確認
tar.exe -xf ..\学籍番号_ex07_code.zip -C ..\提出確認
foreach ($f in 'tasks/control_task.c','tasks/processor_task.c','tests/student_cases.c') {
    (Get-FileHash $f).Hash -eq (Get-FileHash (Join-Path '..\提出確認' $f)).Hash
}
```

ZIP直下には `tasks/control_task.c`，`tasks/processor_task.c`，`tests/student_cases.c` の3ファイルのみを収めます．親フォルダー，実行ファイル，build，ログ，Word原稿は提出対象外です．

## 参照

完成部品と監視処理の公開契約は [第5回の固定版](https://github.com/compsys-titech/compsys-ex05/tree/0402dc01dca674682d64f18f0ddc06df2430c01a)・[第6回の固定版](https://github.com/compsys-titech/compsys-ex06/tree/19072d72d6f6722a9d9b518164e3ed5da1746fbe) に対応します．命令形式と32ビット整数演算の原典は [RISC-V Unprivileged ISA，RV32I](https://docs.riscv.org/reference/isa/v20260120/unpriv/rv32.html) です．
