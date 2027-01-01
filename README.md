# 概要

水地が自作したプログラミング言語mua1で記述したtxtファイルをmua1コンパイラで機械語のcsvファイルに変換します。  
変換したプログラムは水地が自作したMinecraft内のレッドストーンCPU「CREDJXXXVII」で動かすことを想定しています。  
機械語csvファイルにレッドストーンCPUのROMの座標を入力し、CREDJXXXVII_to_mcfunctionでmcfunctionファイルに変換します。  
Minecraft内で実行することでレッドストーンCPUにプログラムが書き込まれ、実行できる状態になります。  

# レッドストーンCPUのダウンロード

レッドストーンCPU「CREDJXXXVII」はこちらのサイトで配布しています。  
https://redtact.com/circuits/AAfDjx1iQZru

このレッドストーンCPUや、ツールが生成するmcfunctionファイルはMinecraft JavaEdition 1.20.4での動作を想定しています。  
それ以外のバージョンでは機能しない可能性があります。

# ツールについて

`mua1v1Compiler.exe`はmua1言語のバージョン1であるmua1v1で書かれたプログラムをCREDJXXXVIIの命令に変換してcsvファイルとして出力します。

`CREDJXXXVII_to_mcfunction.exe`はCREDJXXXVIIの命令のcsvファイルをCPUのROMに書き込めるmcfunctionファイルに変換します。

> **Windowsの警告画面について**  
> 実行時に「WindowsによってPCが保護されました」という警告が表示される場合があります。  
> これは、実行ファイルの発行元がWindowsによって確認できない場合などに表示される警告です。  
> 本プログラムは水地が自作したものですが、予期しない不具合が発生する可能性もあります。  
> 使用する際は、必要に応じてソースコードを確認したうえで、自己責任でご利用ください。  

# 使い方

1. txtファイルを作成しmua1言語でプログラムを書きます(mua1v1_Sampleフォルダにサンプルプログラムが入っています。初めての場合は一連の流れを理解するために最初に使用してみることをおすすめします。また、mua1言語の書き方の参考にしてください。)
2. `mua1v1Compiler.exe`を起動し、コンパイルするtxtファイルを選択します。コンパイルが完了したら名前を付けてcsvファイルを保存してください。(コンパイル時のエラー内容を出力するerror_log.txtも生成します。)
3. csvファイルの1行目にレッドストーンCPUのROMの0番地のブロック座標を入力します。
4. `CREDJXXXVII_to_mcfunction.exe`を起動し、csvファイルを選択します。変換が完了したら名前を付けてmcfunctionファイルを保存してください。
5. mcfunctionファイルをMinecraftのフォルダ内に入れます。
6. Minecraft内で`/reload`コマンドを使用した後、`/function`コマンドを使用してmcfunctionを実行してください

# ライセンス

本ツールはMIT Licenseのもとで公開しています。
