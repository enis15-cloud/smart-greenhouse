"""Fotografta bitkiyi arka plandan ayirir ve olcer.

Her piksele "yapraga ne kadar benziyor" puani verilir. Puan, LAB renk
uzayindaki parlaklik (L), yesil (a*) ve sari (b*) degerlerinden hesaplanir.
Agirliklar ve esik, kalibrasyonda senin bitkinin ve arka planinin
renklerinden cikarilir. 0 puan arka plan, 1 puan yaprak demektir.
"""
import cv2
import numpy as np

GENISLIK = 800      # butun fotograflar bu genislikte olculur
ESIK_KESIN = 0.45   # bunun ustu kesin yaprak
# Kesin yapraga bitisik pikseller icin daha dusuk bir "kenar" esigi kullanilir;
# ince yaprak uclari boyle yakalanir. Degeri kalibrasyon, arka planin ne kadar
# karisik olduguna bakarak secer: duz fonda dusuk, toprakta yuksek.
KENAR_ARALIK = (0.215, 0.36)
YESIL = np.array([0.0, -0.75, 0.66], np.float32)  # genel "yesillik" yonu


def hazirla(fotolar):
    """Bir foto ya da ayni anda cekilmis birkac fotoyu olcume hazirlar."""
    if isinstance(fotolar, np.ndarray):
        fotolar = [fotolar]
    ort = np.mean([f.astype(np.float32) for f in fotolar], axis=0)
    olcek = GENISLIK / ort.shape[1]
    ara = cv2.INTER_AREA if olcek < 1 else cv2.INTER_LINEAR
    ort = cv2.resize(ort, None, fx=olcek, fy=olcek, interpolation=ara)
    return np.clip(ort, 0, 255).astype(np.uint8)


def _lab(foto):
    lab = cv2.cvtColor(foto, cv2.COLOR_BGR2LAB).astype(np.float32)
    lab[..., 1:] = cv2.GaussianBlur(lab[..., 1:], (3, 3), 0) - 128
    return lab


def _kenar(lab):
    """Fotografin kenarindaki 44 noktanin rengi. Kamera sabitse degismemesi
    gerekir; degisirse isik ya da renk ayari kaymistir, olcumde duzeltilir."""
    kucuk = cv2.resize(lab, (16, 12), interpolation=cv2.INTER_AREA)
    return np.concatenate([kucuk[0], kucuk[1:, 0], kucuk[1:, -1], kucuk[1, 1:-1][::2][:6]])


def _puan(foto, ayar):
    lab = _lab(foto)
    kayma = np.median(_kenar(lab) - np.array(ayar["zemin"], np.float32), axis=0)
    lab = lab - np.clip(kayma, [-40, -12, -12], [40, 12, 12])
    return lab, lab @ np.array(ayar["agirlik"], np.float32) + ayar["sabit"]


def _temizle(kesin, aday):
    """Kesin yapraga degen adaylari tutar, kucuk lekeleri atar."""
    aday = cv2.morphologyEx(aday, cv2.MORPH_CLOSE, np.ones((3, 3), np.uint8))
    n, etiket, ist, _ = cv2.connectedComponentsWithStats(aday)
    sonuc = np.zeros_like(aday)
    if n < 2:
        return sonuc
    guc = np.bincount(etiket[kesin > 0], minlength=n)
    guc[0] = 0
    ana = int(np.argmax(guc))
    if guc[ana] < 25:
        return sonuc
    yakin = cv2.dilate((etiket == ana).astype(np.uint8), np.ones((31, 31), np.uint8)) > 0
    yakin_etiket = set(np.unique(etiket[yakin]))
    for i in range(1, n):
        buyuk = guc[i] > 0.10 * guc[ana]
        parca = guc[i] >= 12 and i in yakin_etiket
        if i == ana or buyuk or parca:
            sonuc[etiket == i] = 255
    return sonuc


def bitkiyi_bul(foto, ayar):
    """hazirla() cikisinda bitki maskesi (0/255)."""
    lab, puan = _puan(foto, ayar)
    h, w = puan.shape
    x1, y1, x2, y2 = ayar["bolge"]
    icerde = np.zeros((h, w), bool)
    icerde[int(y1 * h):int(np.ceil(y2 * h)), int(x1 * w):int(np.ceil(x2 * w))] = True
    kesin = ((puan > ESIK_KESIN) & icerde).astype(np.uint8) * 255
    aday = ((puan > ayar["kenar"]) & icerde).astype(np.uint8) * 255
    # Sararmis yaprak yesil puani alamaz; bitkiye bitisik, duzgun ve genis
    # sari yuzeyleri de yaprak say. Topraktaki kucuk taneler elenir.
    sari = ((lab[..., 2] > 0.8 * ayar["yaprak_b"]) & (lab[..., 1] < 14) & icerde).astype(np.uint8) * 255
    sari = cv2.morphologyEx(sari, cv2.MORPH_OPEN, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (13, 13)))
    return _temizle(kesin | sari, aday | sari)


def olc(foto, ayar):
    """Fotografi olcer; (sonuc sozlugu, maske) dondurur."""
    maske = bitkiyi_bul(foto, ayar)
    ys, xs = np.nonzero(maske)
    if len(ys) == 0:
        return {"alan": 0, "alan_yuzde": 0.0, "boy": 0, "en": 0, "sari_yuzde": 0.0}, maske
    lab, _ = _puan(foto, ayar)
    ic = cv2.erode(maske, np.ones((3, 3), np.uint8)) > 0
    if ic.sum() < 50:
        ic = maske > 0
    aci = np.degrees(np.arctan2(lab[ic][:, 2], lab[ic][:, 1]))
    return {
        "alan": int(len(ys)),
        "alan_yuzde": round(100 * len(ys) / maske.size, 3),
        "boy": int(ys.max() - ys.min() + 1),
        "en": int(xs.max() - xs.min() + 1),
        "sari_yuzde": round(100 * float((aci < ayar["renk_acisi"] - 14).mean()), 1),
    }, maske


def kalibre_et(foto, noktalar=None, ad="Bitkim", bolge=(0, 0, 1, 1)):
    """Bitkiye ozel ayar cikarir.

    noktalar: yaprak uzerinde 0-1 araliginda (x, y) tiklamalari. Verilmezse
    fotograftaki en yesil yerler yaprak kabul edilir.
    """
    h, w = foto.shape[:2]
    lab = _lab(foto)
    yesillik = lab @ YESIL
    if noktalar:
        ornek = []
        for x, y in noktalar:
            px, py = int(np.clip(x * w, 6, w - 7)), int(np.clip(y * h, 6, h - 7))
            # Tiklama ince yapragi kacirmis olabilir: cevredeki en yesil pikseller.
            pencere = lab[py - 6:py + 7, px - 6:px + 7].reshape(-1, 3)
            ornek.append(pencere[np.argsort(yesillik[py - 6:py + 7, px - 6:px + 7].ravel())[-12:]])
        ornek = np.concatenate(ornek)
    else:
        x1, y1, x2, y2 = bolge
        ic = np.zeros((h, w), bool)
        ic[int(y1 * h):int(y2 * h), int(x1 * w):int(x2 * w)] = True
        puanlar = cv2.GaussianBlur(yesillik, (5, 5), 0)
        ornek = lab[ic & (puanlar >= np.percentile(puanlar[ic], 99.6))]

    yaprak = np.median(ornek, axis=0)
    zemin = _kenar(lab)
    if (yaprak - np.median(lab.reshape(-1, 3), axis=0)) @ YESIL < 6 and yaprak @ YESIL < 12:
        raise ValueError("Yaprak arka plandan ayrilmiyor. Yapragin ortasina tikla, "
                         "arkaya yesil olmayan duz bir yuzey koy ya da isigi artir.")

    # Arka plan: rengi yapraga benzemeyen her sey.
    renk_uzak = np.linalg.norm(lab[..., 1:] - yaprak[1:], axis=2)
    ayirt = 0.55 * np.linalg.norm(yaprak[1:] - np.median(lab[..., 1:].reshape(-1, 2), axis=0))
    arka = lab[renk_uzak > ayirt]
    arka_ort = np.median(arka, axis=0)

    # Dogrusal ayirt edici: arka plani en iyi ayiran L, a*, b* karisimi.
    kov = np.cov(arka[:: max(1, len(arka) // 20000)].T) + np.diag([25.0, 5.0, 5.0])
    agirlik = np.linalg.solve(kov, yaprak - arka_ort)
    aralik = float(agirlik @ (yaprak - arka_ort))
    agirlik = agirlik / aralik
    sabit = float(-agirlik @ arka_ort)

    puan = lab @ agirlik + sabit
    bitki_yakini = cv2.dilate((puan > ESIK_KESIN).astype(np.uint8), np.ones((15, 15), np.uint8)) > 0
    x1, y1, x2, y2 = bolge
    ic = np.zeros((h, w), bool)
    ic[int(y1 * h):int(y2 * h), int(x1 * w):int(x2 * w)] = True
    arka_puan = puan[ic & ~bitki_yakini]
    tepe = np.percentile(arka_puan, 99) if len(arka_puan) > 100 else KENAR_ARALIK[1]
    kenar = float(np.clip(tepe + 0.06, *KENAR_ARALIK))
    return {
        "ad": ad,
        "agirlik": [round(float(v), 6) for v in agirlik],
        "sabit": round(sabit, 5),
        "kenar": round(kenar, 3),
        "zemin": [[round(float(v), 1) for v in renk] for renk in zemin],
        "renk_acisi": round(float(np.degrees(np.arctan2(yaprak[2], yaprak[1]))), 1),
        "yaprak_b": round(float(yaprak[2]), 1),
        "bolge": [float(v) for v in bolge],
    }


def isaretle(foto, maske):
    """Bulunan bitkinin cevresini fotografin uzerine cizer."""
    cikti = foto.copy()
    konturlar, _ = cv2.findContours(maske, cv2.RETR_LIST, cv2.CHAIN_APPROX_NONE)
    cv2.drawContours(cikti, konturlar, -1, (255, 0, 255), 2)
    return cikti
