<div align="center">

# ねこねこみみみみ！

**VRChat の「撫でられた感覚」を、現実の振動で返す後付けハプティクスデバイス**

<img src="docs/image/device.png" width="420">

</div>

---

## これは何？

「かわいい子になでられたい！」——でも、VRChat でアバターの猫耳を撫でられても、現実の自分には何も感じられません。

**ねこねこみみみみ！** は、その「あと一歩」を埋めるデバイスです。VRChat 内でアバターの耳に触れられると、その接触を OSC で受け取り、頭に取り付けた振動モーターで「撫でられた位置と強さ」を再現します。

そして最大の特長は、**市販のどんな猫耳カチューシャ（や帽子など）にも、好きな位置に後付けできる**こと。3D プリント製のケーブルチェーンで長さを自由に変えられ、振動子は最大 6 個まで接続できます。猫耳はあくまで一例で、**誰でも自分だけのハプティクスデバイスを作れる土台**になっています。

OSS プロジェクト [senseshift-hardware](https://github.com/senseshift/senseshift-hardware) を参考に設計しました。

## 仕組み

```
[VRChat] --(接触)--> [PC: OSC送信] --(Wi-Fi/OSC)--> [XIAO ESP32C3]
                                                          |
                                                  PWM制御（強さ）
                                                          v
                                        [トランジスタアレイ TBD62003APG]
                                                          |
                                                          v
                                    [振動モーター ×6（左右の耳元に3つずつ）]
```

VRChat 内の接触イベントを OSC で受信し、XIAO ESP32C3 が頭部のモーターを PWM で駆動します。PWM のデューティ比で振動の強弱を、6 個のモーターの個別制御で「位置」を表現します。

### モーター配置

```
        [前（おでこ）]

   左側               右側
   ●──●──●       ●──●──●
   前  中  後       前  中  後

        [後（後頭部）]
```

## ハードウェア

| 品名 | 型番／メーカー | 個数 |
| --- | --- | --: |
| マイコンボード | Seeed Studio XIAO ESP32C3 | 1 |
| DMOS トランジスタアレイ | TBD62003APG / Toshiba | 1 |
| ERM コイン型振動モーター | 10mm コイン型 3V | 6 |
| ショットキーダイオード | 1N5819（40V/1A） | 6 |
| LDO 3.3V/1A | BA033CC0T / ROHM | 1 |
| 電解コンデンサ | 1000µF（耐圧 10V〜） | 1 |

部品はすべて専用に設計したプリント基板（KiCad）に実装しています。基板を収めるケースと配線用のケーブルチェーンは 3D プリントで自作しました。

<div align="center">
<img src="docs/image/pcb_3d.png" width="320">
<img src="docs/image/schematic.png" width="300">
</div>

## リポジトリ構成

| ディレクトリ | 内容 |
| --- | --- |
| `firmware/` | XIAO ESP32C3 用ファームウェア（PlatformIO / Arduino）。OSC 受信とモーター制御 |
| `electric/` | 回路図・基板（KiCad）と製造データ |
| `3Dmodel/` | ケースとケーブルチェーンの 3D モデル（STL / 3MF）。`vr2.1_SpongeLink/` はモーターの周りにスポンジを入れられるリンク |
| `hard-test/` | ハードウェア動作確認用のテストコード |
| `tools/vibration-sim/` | 振動の漏れ（クロストーク）を比べる簡易シミュレーション |
| `docs/` | 作品紹介・画像・各種ドキュメント |

## ビルド・書き込み

ファームウェアは [PlatformIO](https://platformio.org/) で管理しています。

```sh
cd firmware
pio run            # ビルド
pio run -t upload  # XIAO ESP32C3 へ書き込み
```

主な依存ライブラリ（`firmware/platformio.ini`）:
- `hideakitai/ArduinoOSC` — OSC 受信
- `khoih-prog/ESP_WiFiManager_Lite` — Wi-Fi 設定

## 参考

- [自作ハプティクスベストを作ってみた。｜KirisameNanoha](https://note.com/kirisamenanoha/n/n8a3842eb5d57)
- [senseshift/senseshift-hardware](https://github.com/senseshift/senseshift-hardware)
- [VRChat と OSC の連携について｜KirisameNanoha](https://note.com/kirisamenanoha/n/n18400ababb78)

---

<details>
<summary>設計メモ（検討の経緯）</summary>

### アクチュエータの選定

**ERM（偏心回転質量）** … PWM で制御。コイン型／円筒型／コア型。
**LRA（線形共振）** … 専用ドライバが必要。コイン型／バー型／Y 軸（平行）／Z 軸（垂直）。

当初は LRA コイン型（Z 軸）+ ドライバ DRV2605 で本格的に作る案だったが、**LRA が入手しづらい**ため断念。最終的に、入手しやすい **ERM コイン型** を採用した。

### 1 チャンネル分の回路（概念図）

```
                 VMOTOR
                    |
                +---+---+
                |  ERM  |
                | Motor |
                +---+---+
                    |
                    +----------+
                    |          |
                    |        |<| D1（SS14 / 1N5819）
                    |          |
                    |          +---- VMOTOR
                  Drain
                N-MOSFET ---- Gate
                  Source
                    |
                   GND

XIAO GPIO PWM ----[100Ω]---- Gate
                         |
                       [100kΩ]
                         |
                        GND
```

MOSFET の ON/OFF 比（PWM デューティ比）で振動の強さを決める。

### 電源について

電源は USB（VBUS = 5V、モバイルバッテリーや HMD から給電）を想定。
3.3V の生成には当初 BP5293 を検討したが、**BP5293 は入力 7V 以上が必要**で 5V では動作しないため、低ドロップアウトで 5V→3.3V を作れる **BA033CC0T**（入力 4V〜）に変更した。

</details>
