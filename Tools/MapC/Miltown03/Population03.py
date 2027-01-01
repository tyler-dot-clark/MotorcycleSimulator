"""Stable Miltown 03 planting and sign rules. Clear candidate trees against the final GIS and terrain before installation."""
import hashlib

forbidden = {"M27Yard", "M26Yard", "B", "sign-Park"}


def regenerate(raw):
    """Drop every placement and box of a retired ID without touching its host or shared pivot."""
    output = []
    for line in raw.splitlines(keepends=True):
        fields = line.split()
        if len(fields) > 1 and fields[1].decode() in forbidden:
            if fields[0] not in (b"place", b"box"):
                raise ValueError("Unexpected reference to retired placement")
            if fields[:2] == [b"place", b"M27Yard"] and fields[2] != b"/Game/Miltown/B07/SM_M27Yard.SM_M27Yard":
                raise ValueError("M27Yard identity changed. Review the new piece before retiring it.")
            continue
        output.append(line)
    return b"".join(output)


# Local east/north metres. Front ranks follow pasture margins. Back ranks cover gaps across hollows.
belts = {
    "NorthBack": [
        (-8360, 960), (-8390, 1370), (-8190, 1610), (-7870, 1640), (-7500, 1720),
        (-7080, 1550), (-6810, 1460), (-6530, 1500), (-6230, 1300), (-5930, 1030),
        (-5910, 675), (-5700, 410), (-5550, 190),
    ],
    "WestBack": [
        (-8380, 1350), (-8400, 990), (-8355, 700), (-8150, 300), (-8180, 40),
        (-8080, -290), (-7950, -574), (-8050, -859), (-8020, -1200), (-7920, -1510),
        (-7600, -1640), (-7330, -1850), (-7010, -1887), (-6690, -1902), (-6370, -1780),
        (-6160, -1570),
    ],
    "SouthBack": [
        (-6480, -1875), (-6130, -1690), (-6060, -1410), (-6070, -1110), (-5920, -890),
        (-5980, -620), (-5720, -510), (-5640, -185), (-5500, 62),
    ],
    "Pasture": [
        (-8185, 1420), (-8320, 1165), (-8292, 982), (-8202, 844), (-8210, 680),
        (-8022, 424), (-8007, 210), (-7930, 65), (-7970, -201), (-7820, -333),
    ],
    "MillRace": [
        (-7990, 1492), (-7780, 1545), (-7470, 1520), (-7190, 1485), (-7010, 1392),
        (-6740, 1320), (-6510, 1150), (-6210, 1020), (-6060, 810), (-6050, 538),
        (-5920, 308), (-5850, 150),
    ],
    "WestField": [
        (-8040, -450), (-7760, -521), (-7582, -653), (-7750, -670), (-7902, -740),
        (-7930, -1030), (-7825, -1290), (-7620, -1470), (-7510, -1600), (-7210, -1770),
        (-6970, -1825), (-6740, -1840),
    ],
    "RedClay": [
        (-6875, -1850), (-6570, -1785), (-6410, -1570), (-6320, -1330), (-6275, -1020),
        (-6220, -840), (-6350, -600), (-6200, -430), (-6030, -210),
    ],
    "Creek": [
        (-8375, 575), (-8250, 518), (-8180, 392), (-8070, 260), (-8020, 56),
    ],
    "Ridge": [
        (-7860, 1770), (-7520, 1810), (-7180, 1745), (-6880, 1672), (-6490, 1680),
        (-6150, 1510), (-5960, 1320),
    ],
    "Hollow": [
        (-8265, -1020), (-8230, -524), (-8320, -165), (-8240, 342), (-8295, 523),
    ],
    "Hay": [
        (-7790, -1300), (-7910, -1490), (-7650, -1730), (-7460, -1860),
    ],
}


def seed(name):
    return int.from_bytes(hashlib.sha256(name.encode()).digest()[:4], "little")


def bed(name, coords):
    """Draw a repeatable layered stand, keeping source IDs stable across subsequent masking."""
    import numpy as np
    from scipy.interpolate import CubicSpline

    rng = np.random.default_rng(seed(name))
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.array(coords), axis=0), axis=1))]
    curve = CubicSpline(s, coords)
    thresholds = [-.32, -.89, -2.3, -1.2, -.45, -.41, -.91, -.5]
    for tier in range(8 if name.endswith("Back") else 6):
        low = tier >= 5
        step = 5.35 if low else 7.4
        t = np.arange(0, s[-1], step) + rng.uniform(0, step)
        pos = curve(t)
        forward = curve(t, 1)
        forward /= np.linalg.norm(forward, axis=1, keepdims=True)
        left = forward[:, ::-1] * [-1, 1]
        swale = np.cos(.029*t + 1.4) + .63*np.sin(.016*t) + .4*np.sin(.097*t)
        across = (tier-6)*18.3 + 4 if low else (tier-3)*7.6
        along = rng.uniform(-2, 2, (len(t), 1))
        offset = across*(1 + .26*swale) + 9*swale + 3*np.sin(.13*t) + rng.uniform(-4.5, 4.5, len(t))
        pos += forward*along + left*offset[:, None]
        x, y = pos.T
        mass = .7*np.sin(x/37 + y/29) + .58*np.cos(y/67 - x/28) + rng.uniform(-.78, .78, len(t))
        # Keep the outer ranks inside physical terrain on the west and south margins.
        use = (mass > thresholds[tier]) & (x > -8460) & (y > -1970)
        pine = (np.sin(x/53 + y/55) + .54*np.sin(x/23 - y/19) + rng.normal(0, .54, len(x))) > .48
        code = np.where(pine, rng.choice([7, 8], len(x)), rng.choice([1, 2, 3, 3, 4, 10, 11, 12], len(x)))
        if low:
            h = rng.uniform(5.4, 11.4, len(x))
        else:
            h = rng.uniform(16.2, 23.6, len(x)) + 2.2*pine + 1.7*swale + 1.8*np.sin(x/81)
        # RoadsideTrees limits height by form and crown radius. Preserve width on mature hardwoods.
        aspect = np.where(pine, .353, np.where(np.isin(code, [3, 4, 10]), .416, .497))
        r = h*aspect*rng.uniform(.89, 1.11, len(x))
        for i in np.flatnonzero(use):
            yield (f"ML3-{name}-{tier}-{i:04}", x[i], y[i], code[i], h[i], r[i], rng.uniform(0., 360.), tier)
