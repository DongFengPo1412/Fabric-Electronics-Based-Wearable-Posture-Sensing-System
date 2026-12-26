# Wearable Posture Sensing

衣服に取り付けた ESP8266 / MPU6050 試作機の資料と、後年整備した傾斜角・LED・通信ファームウェアです。実物資料、授業のスケッチ、2026 年の統合版を区別しており、ビルド成功を当時の実機動作の証明とはしていません。

[简体中文](README_ZH.md) · [English](README.md) · **日本語**

[Technical notes](docs/technical-notes.ja.md) · [Setup](docs/setup.ja.md)

## 資料と実装範囲

| 資料 | 確認できる内容 | 範囲 |
| --- | --- | --- |
| 実物写真 | ESP-12F 円形基板、MPU6050、衣服への取り付け | 材料性能、独自 PCB 設計、角度精度は未確認 |
| 授業の 3 スケッチ | 点滅、線形 PWM、Wi-Fi/IMU 初期化と挨拶送信 | 2026-10-23 に誤記、PWM 設定、接続処理を修正。完全な姿勢システムではない |
| 統合版 | 加速度による傾斜推定、共通閾値、LED、HTTP、TCP | 初回登録は 2026-09-15。今回の保守は 2024 年の導入を証明しない |

## データフロー

```mermaid
flowchart LR
 I[MPU6050 checked register read] --> V[Sample validity and accelerometer tilt]
 V --> L[Shared thresholds and GPIO2 PWM]
 V --> H[HTTP JSON and dashboard]
 V --> C[TCP client with retry backoff]
 C --> R[Python receiver]
```

## 主な実装

- GPIO4/5 のソフトウェア TWI は 400 kHz を要求します。IMU の読み取りが 14 バイトに満たない場合は 2 秒後に再初期化します。無効な値が 2 秒間続いた場合も再初期化します。
- LED と画面はピッチ絶対値 >30° またはロール絶対値 >35° を共用。無効データでは消灯し、利用不可を表示。
- GPIO2 のアクティブロー PWM は通常 25 ms ごとに輝度を調整し、警告時は 50 ms ごとに点滅を切り替えます。閾値をまたいでもタイマーを維持し、無効なサンプルでは直ちに消灯します。
- AP+STA、HTTP 画面、有効性と経過時間を含む JSON。取得完了の 200 ms 後に再取得。取得に失敗した場合や、サンプルの経過時間と通信時間の合計が 1,000 ms に達した場合は表示値を消去。
- 有効なサンプルに限り、100 ms 以上の間隔を空けて TCP 送信を試みます。再接続の待ち時間は 2 秒です。付属の Python 受信ツールは有効なフレームを 6 秒間受信しないと接続を閉じます。

## 服飾試作機

![Historical garment prototype](docs/images/demo_e_textile_garment.jpg)

## 構成と再現

```text
src/firmware/
  wearable_posture_node.ino
  posture_logic.h
  network_config.example.h
  examples/                    # separate sketches + tcp_config.example.h
tools/telemetry_receiver.py
tests/
docs/                          # images, technical-notes.*, setup.*
```

[Setup](docs/setup.ja.md)

## 検証と限界

2026-10-23 に ESP8266 core 3.1.2 / MPU6050 1.4.5 で統合版と 3 例程を個別にビルドしました。フィードバック 7 件、模擬ブラウザー 7 件、パーサー 3 件が成功。書き込み、実 IMU、無線通信、周期、消費電力、人体での角度精度は未測定です。依存ライブラリのマクロ再定義警告は残ります。

現在の[受信側テスト](tests/test_telemetry.py)は、データ解析 3 件と無通信時のタイムアウト・再接続 1 件を対象とします。

傾斜推定は加速度のみで、センサーフュージョン、ヨー角/軌跡、ひずみ計測、医療診断はありません。校正、実機での障害復帰、時間測定が次の課題です。個人とチームの担当、当時のファームウェア、材料・電源構成は原資料での確認が必要です。コードの許諾は [LICENSE](LICENSE) を参照し、第三者の画像・部品資料には自動適用しません。
