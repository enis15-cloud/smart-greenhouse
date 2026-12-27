"""Bitki gelisim takibi.

ESP32-CAM'den duzenli fotograf alir, bitkiyi olcer, kaydeder ve sonuclari
http://localhost:8000 adresindeki sayfada gosterir.

Calistirma:  python bitki_takip.py        (Windows'ta Baslat.bat)
"""
import argparse
import csv
import json
import statistics
import threading
import time
import urllib.request
import webbrowser
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import cv2
import numpy as np

import bitki_analiz as analiz

KLASOR = Path(__file__).resolve().parent
SUTUNLAR = ["tarih", "alan_yuzde", "buyume_yuzde", "boy", "en", "sari_yuzde",
            "hava_c", "hava_nem", "toprak_c", "toprak_nem", "toprak_ham", "lux", "foto"]
KARE_SAYISI = 5      # her olcumde ortalamasi alinan fotograf
KARANLIK = 28        # ortalama parlaklik bunun altindaysa olcme


class Takip:
    def __init__(self, kayit, ana, aralik):
        self.kayit = Path(kayit)
        (self.kayit / "fotolar").mkdir(parents=True, exist_ok=True)
        self.kilit = threading.RLock()
        self.ayar = {"ana": ana or "sera.local", "aralik_dk": aralik or 30, "bitki": None}
        dosya = self.kayit / "ayar.json"
        if dosya.exists():
            self.ayar.update(json.loads(dosya.read_text(encoding="utf-8")))
        if ana:
            self.ayar["ana"] = ana
        if aralik:
            self.ayar["aralik_dk"] = aralik
        self.olcumler = self._oku()
        self.mesaj = ""
        self.foto = None        # son hazirlanmis fotograf
        self.isaretli = None    # ayni fotograf, bitki cevresi cizili
        son = sorted((self.kayit / "fotolar").glob("*.jpg"))
        if son:
            self._goster(cv2.imread(str(son[-1])))

    # ---------- dosyalar ----------
    def _ayar_yaz(self):
        (self.kayit / "ayar.json").write_text(
            json.dumps(self.ayar, ensure_ascii=False, indent=2), encoding="utf-8")

    def _oku(self):
        dosya = self.kayit / "olcumler.csv"
        if not dosya.exists():
            return []
        with dosya.open(encoding="utf-8-sig", newline="") as f:
            satirlar = list(csv.DictReader(f, delimiter=";"))
        for s in satirlar:
            for k in SUTUNLAR[1:-1]:
                s[k] = float(s[k].replace(",", ".")) if s.get(k) else None
        return satirlar

    def _yaz(self):
        # Noktali virgul ve ondalik virgul: Turkce Excel dogrudan acar.
        with (self.kayit / "olcumler.csv").open("w", encoding="utf-8-sig", newline="") as f:
            y = csv.writer(f, delimiter=";")
            y.writerow(SUTUNLAR)
            for s in self.olcumler:
                y.writerow(["" if s.get(k) is None else str(s[k]).replace(".", ",")
                            if isinstance(s[k], float) else s[k] for k in SUTUNLAR])

    # ---------- ag ----------
    def _al(self, adres, sure=8):
        with urllib.request.urlopen(adres, timeout=sure) as r:
            return r.read()

    def sensorler(self):
        return json.loads(self._al(f"http://{self.ayar['ana']}/api/durum"))

    def fotograf_al(self):
        try:
            durum = self.sensorler()
        except Exception as h:
            raise RuntimeError(f"Ana karta ulaşılamadı ({self.ayar['ana']}). "
                               "TFT ekranda yazan IP adresini aşağıya yaz.") from h
        if not durum.get("kamera"):
            raise RuntimeError("Ana kart kamerayı görmüyor. ESP32-CAM açık ve aynı Wi-Fi'de mi?")
        kareler = []
        for _ in range(KARE_SAYISI):
            try:
                ham = self._al(f"http://{durum['kamera']}/foto.jpg")
                kare = cv2.imdecode(np.frombuffer(ham, np.uint8), cv2.IMREAD_COLOR)
                if kare is not None and (not kareler or kare.shape == kareler[0].shape):
                    kareler.append(kare)
            except Exception:
                pass
            time.sleep(0.15)
        if len(kareler) < 3:
            raise RuntimeError("Kameradan yeterli fotoğraf alınamadı. Bağlantı zayıf olabilir.")
        return analiz.hazirla(kareler), durum

    # ---------- olcum ----------
    def _goster(self, foto):
        self.foto = foto
        self.isaretli = foto
        if self.ayar["bitki"]:
            _, maske = analiz.olc(foto, self.ayar["bitki"])
            self.isaretli = analiz.isaretle(foto, maske)

    def olc(self):
        with self.kilit:
            foto, durum = self.fotograf_al()
            self._goster(foto)
            if not self.ayar["bitki"]:
                self.mesaj = "Fotoğraf alındı. Ölçüm için önce bitkiyi tanıt."
                return
            if foto.mean() < KARANLIK:
                self.mesaj = "Ortam çok karanlık, bu ölçüm kaydedilmedi."
                return
            sonuc, _ = analiz.olc(foto, self.ayar["bitki"])
            if sonuc["alan"] == 0:
                self.mesaj = "Fotoğrafta bitki bulunamadı, ölçüm kaydedilmedi."
                return
            simdi = datetime.now()
            ad = simdi.strftime("%Y-%m-%d_%H-%M-%S") + ".jpg"
            cv2.imwrite(str(self.kayit / "fotolar" / ad), foto, [cv2.IMWRITE_JPEG_QUALITY, 92])
            satir = {"tarih": simdi.strftime("%Y-%m-%d %H:%M:%S"), "foto": ad}
            satir.update({k: float(sonuc[k]) for k in ("alan_yuzde", "boy", "en", "sari_yuzde")})
            for k in ("hava_c", "hava_nem", "toprak_c", "toprak_nem", "toprak_ham", "lux"):
                satir[k] = None if durum.get(k) is None else float(durum[k])
            self.olcumler.append(satir)
            self._buyume_hesapla()
            self._yaz()
            self.mesaj = ""

    def _buyume_hesapla(self):
        """Buyume, kalibrasyondan sonraki ilk 3 olcumun ortancasina goredir."""
        bas = self.ayar.get("baslangic") or ""
        gecerli = [s for s in self.olcumler if s["tarih"] >= bas]
        if not gecerli:
            return
        temel = statistics.median(s["alan_yuzde"] for s in gecerli[:3])
        for s in gecerli:
            s["buyume_yuzde"] = round(100 * (s["alan_yuzde"] / temel - 1), 1)

    def kalibre(self, noktalar, bolge):
        with self.kilit:
            if self.foto is None:
                raise RuntimeError("Önce bir fotoğraf çek.")
            ayar = analiz.kalibre_et(self.foto, noktalar or None, "Bitkim", bolge or (0, 0, 1, 1))
            sonuc, maske = analiz.olc(self.foto, ayar)
            if sonuc["alan"] == 0:
                raise RuntimeError("Bitki ayrılamadı. Yaprağın ortasına tıklayıp tekrar dene.")
            self.ayar["bitki"] = ayar
            self.ayar["baslangic"] = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            self._ayar_yaz()
            self.isaretli = analiz.isaretle(self.foto, maske)
            self.mesaj = "Bitki tanıtıldı. Mor çizgi yaprakları doğru çevreliyorsa hazır."
            return sonuc

    def ayarla(self, ana, aralik):
        with self.kilit:
            ana = str(ana).strip().replace("http://", "").strip("/")
            if not ana or any(c in ana for c in " /?#@\\"):
                raise RuntimeError("Adres geçersiz. Örnek: 192.168.1.105")
            self.ayar["ana"] = ana
            self.ayar["aralik_dk"] = min(1440, max(1, int(aralik)))
            self._ayar_yaz()

    def durum(self):
        with self.kilit:
            return {"mesaj": self.mesaj, "ana": self.ayar["ana"], "aralik_dk": self.ayar["aralik_dk"],
                    "kalibre": bool(self.ayar["bitki"]), "foto_var": self.foto is not None,
                    "baslangic": self.ayar.get("baslangic"), "olcumler": self.olcumler[-2000:]}

    def dongu(self):
        while True:
            try:
                self.olc()
            except Exception as h:
                self.mesaj = str(h)
            bas = time.time()  # aralik sayfadan degisirse hemen gecerli olsun
            while time.time() - bas < self.ayar["aralik_dk"] * 60:
                time.sleep(1)


def sunucu_yap(takip, port):
    class Istek(BaseHTTPRequestHandler):
        def _gonder(self, kod, tur, veri):
            self.send_response(kod)
            self.send_header("Content-Type", tur)
            self.send_header("Content-Length", str(len(veri)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(veri)

        def _json(self, veri, kod=200):
            self._gonder(kod, "application/json; charset=utf-8", json.dumps(veri, ensure_ascii=False).encode())

        def do_GET(self):
            yol = self.path.split("?")[0]
            if yol == "/":
                self._gonder(200, "text/html; charset=utf-8", (KLASOR / "panel.html").read_bytes())
            elif yol == "/durum":
                self._json(takip.durum())
            elif yol in ("/ham.jpg", "/isaretli.jpg"):
                foto = takip.foto if yol == "/ham.jpg" else takip.isaretli
                if foto is None:
                    self._gonder(404, "text/plain", b"yok")
                else:
                    self._gonder(200, "image/jpeg", cv2.imencode(".jpg", foto)[1].tobytes())
            else:
                self._gonder(404, "text/plain", b"yok")

        def do_POST(self):
            # Baska bir sitenin bu sayfaya komut gondermesini engelle.
            if self.headers.get("Content-Type") != "application/json":
                return self._json({"hata": "Geçersiz istek"}, 415)
            try:
                veri = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))) or b"{}")
                if self.path == "/cek":
                    takip.olc()
                elif self.path == "/kalibre":
                    takip.kalibre(veri.get("noktalar"), veri.get("bolge"))
                elif self.path == "/ayar":
                    takip.ayarla(veri["ana"], veri["aralik_dk"])
                else:
                    return self._json({"hata": "Bilinmeyen komut"}, 404)
                self._json(takip.durum())
            except Exception as h:
                self._json({"hata": str(h)}, 400)

        def log_message(self, *a):
            pass

    return ThreadingHTTPServer(("127.0.0.1", port), Istek)


def main():
    p = argparse.ArgumentParser(description="ESP32-CAM ile bitki gelisim takibi")
    p.add_argument("--ana", help="ana kartin adresi, ornek 192.168.1.105")
    p.add_argument("--aralik", type=int, help="olcum araligi, dakika")
    p.add_argument("--kayit", default=str(KLASOR / "kayitlar"))
    p.add_argument("--port", type=int, default=8000)
    p.add_argument("--tarayici-acma", action="store_true")
    a = p.parse_args()
    takip = Takip(a.kayit, a.ana, a.aralik)
    sunucu = sunucu_yap(takip, a.port)
    threading.Thread(target=takip.dongu, daemon=True).start()
    adres = f"http://localhost:{a.port}"
    print(f"Bitki takibi calisiyor: {adres}\nKapatmak icin bu pencerede Ctrl+C.")
    if not a.tarayici_acma:
        webbrowser.open(adres)
    try:
        sunucu.serve_forever()
    except KeyboardInterrupt:
        print("Kapatildi.")


if __name__ == "__main__":
    main()
