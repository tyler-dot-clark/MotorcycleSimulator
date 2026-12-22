"""Metre-based longitudinal design, independent of the GIS and tile layout."""
import numpy as np
from scipy import sparse
from scipy.sparse.linalg import spsolve


# Simulation design constraints. Grade is percent rise per horizontal metre.
DEFAULTS = {
    "max_grade_pct": 9.5,
    "max_change_pct_per_m": 0.42,
    "smoothing_m": 10.0,
    "terminal_length_m": 9.0,
    "terminal_grade_pct": 2.0,
}


def _samples(s, z):
    s, z = np.asarray(s, float), np.asarray(z, float)
    if (s.ndim != 1 or len(s) < 3 or s.shape != z.shape or
            not np.isfinite([s, z]).all() or np.any(np.diff(s) <= 0)):
        raise ValueError("Provide at least three increasing finite stations and matching heights in metres")
    return s, z


def metrics(s, z):
    """Signed extremes by magnitude, in the direction of increasing station."""
    s, z = _samples(s, z)
    mid = (s[1:] + s[:-1]) / 2
    g = 100 * np.diff(z) / np.diff(s)
    rate = np.diff(g) / np.diff(mid)
    i, j = np.argmax(abs(g)), np.argmax(abs(rate))
    result = dict(peak_grade_pct=float(g[i]), peak_grade_m=float(mid[i]),
                  peak_change_pct_per_m=float(rate[j]), peak_change_m=float(s[j + 1]))
    for width in (30, 100):
        # On a polyline a window's grade is linear until either end meets a knot.
        # Evaluate both sets. Rounding to an integer number of samples biases peaks.
        starts = np.unique(np.r_[s[s <= s[-1] - width], s[s >= s[0] + width] - width])
        window = None
        if len(starts):
            rise = np.interp(starts + width, s, z) - np.interp(starts, s, z)
            k = np.argmax(abs(rise))
            window = dict(start_m=float(starts[k]), end_m=float(starts[k] + width),
                          grade_pct=float(100 * rise[k] / width))
        result[f"{width}m"] = window
    return result


def _fit(target, step, start_grade, max_grade, max_rate, length):
    """Minimize sum((z-ground)^2 + length^4 * grade_rate^2) under slope bounds.

    Unknowns are offsets from the last locked height. D is the left difference
    operator with that offset fixed to zero. Only the first row of D D needs
    the incoming grade, which makes the tie a proper vertical transition.
    The log barrier keeps every iterate feasible. Each Newton solve has five
    diagonals regardless of road length. No dense matrix of station pairs.
    """
    n = len(target)
    D = sparse.diags([1., -1.], [0, -1], shape=(n, n), format="csc") / step
    A = sparse.vstack((D, D @ D), format="csc")
    offset = np.zeros(2 * n)
    offset[n] = -start_grade / step
    bounds = np.r_[max_grade, np.full(n, max_rate)]
    weight = np.r_[np.zeros(n), np.full(n, length**4)]
    # Move towards level at a feasible rate. Use a nearly full rate if the
    # supplied tie is itself near a limit or close to the terminal zone.
    seed = np.maximum(abs(start_grade) - .999 * max_rate * step * np.arange(1, n + 1), 0.)
    if np.any(seed >= max_grade):
        raise ValueError("Locked departure slope cannot reach design grade in the available length. "
                         "Check final pinned heights, approach length and grade-change limit")
    z = np.sign(start_grade) * step * np.cumsum(seed)
    identity = sparse.eye(n, format="csc")

    def objective(heights, x):
        return (0.5 * np.sum((heights - target)**2) +
                0.5 * np.sum(weight * x**2) -
                mu * np.sum(np.log1p(-(x / bounds)**2)))

    for mu in (1., .1, .01, .001, .0001, .00001, .000001):
        for _ in range(64):
            x = A @ z + offset
            a, b = 1 / (bounds - x), 1 / (bounds + x)
            grad = z - target + A.T @ (weight * x + mu * (a - b))
            diag = weight + mu * (a**2 + b**2)
            hess = identity + A.T @ A.multiply(diag[:, None])
            delta = spsolve(hess, -grad, permc_spec="NATURAL")
            descent = float(-np.sum(delta * grad))
            if descent < 1e-10 or np.max(abs(delta)) < 1e-8:
                break
            # Bound the step before backtracking so the log stays defined.
            dx = A @ delta
            scale = min(1., .99 / max(np.max(a * dx), np.max(-b * dx)))
            old = objective(z, x)
            for _ in range(40):
                if objective(z + scale * delta, x + scale * dx) <= old - .01 * scale * descent:
                    break
                scale *= .5
            else:
                raise ValueError("Profile line search failed. Check height scale and grade limits")
            z += scale * delta
        else:
            raise ValueError("Profile fit did not converge. Check preset and incoming grade")
    if not np.isfinite(z).all() or np.any(abs(A @ z + offset) > bounds + 1e-9):
        raise ValueError("Profile did not meet grade constraints. Review tie slope and spacing")
    return z


def solve(s, raw, tie_z, tie_grade, preset, fixed=None):
    """Fit one whole profile on evenly spaced horizontal stations in metres.

    tie_grade is fractional rise/run. An optional immutable prefix (including
    tie_z) follows the real paved surface and shoulder. Its final slope then
    supplies the incoming grade. No filtering or regrading of the prefix.
    """
    s, raw = _samples(s, raw)
    step = s[1] - s[0]
    if not np.allclose(np.diff(s), step, rtol=1e-7, atol=1e-9):
        raise ValueError("Resample the complete profile on equally spaced horizontal stations")
    cfg = DEFAULTS | preset
    limit = float(cfg["max_grade_pct"])
    rate = float(cfg["max_change_pct_per_m"])
    smooth = float(cfg["smoothing_m"])
    terminal = float(cfg["terminal_length_m"])
    approach = float(cfg["terminal_grade_pct"])
    if (not np.isfinite([limit, rate, smooth, terminal, approach, tie_z, tie_grade]).all()
            or not (0 < limit <= 100 and 0 < rate <= 100 and 0 < smooth <= 100
                    and terminal >= 0 and 0 < approach <= 100)):
        raise ValueError("Check finite tie and grade settings. Use positive percentages and smoothing length")
    pinned = np.asarray([tie_z] if fixed is None else fixed, float)
    if (pinned.ndim != 1 or not len(pinned) or not np.isfinite(pinned).all()
            or abs(pinned[0] - tie_z) > 1e-6 or len(pinned) >= len(s) - 1):
        raise ValueError("Start the locked prefix at the actual tie height and leave two free stations")
    k = len(pinned)
    if k > 1:
        tie_grade = (pinned[-1] - pinned[-2]) / step
    if s[-1] - s[k - 1] <= terminal:
        raise ValueError("Provide additional road length before the turnaround")
    # Limit every interval touching the terminal zone, including its first fraction.
    grades = np.where(s[k:] > s[-1] - terminal, min(limit, approach), limit) / 100
    free = _fit(raw[k:] - pinned[-1], step, tie_grade, grades, rate / 100, smooth)
    return np.r_[pinned, pinned[-1] + free]
