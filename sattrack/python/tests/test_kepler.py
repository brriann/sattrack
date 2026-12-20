import math

import pytest

from sattrack.kepler import eccentric_to_true, elements_to_rv, solve_kepler

MU = 398600.4418


def test_vallado_example_2_1():
    # M = 235.4 deg, e = 0.4 -> E = 220.512074767522 deg
    E = solve_kepler(math.radians(235.4), 0.4)
    assert math.degrees(E) % 360 == pytest.approx(220.512074767522, abs=1e-9)


@pytest.mark.parametrize("e", [0.0, 0.1, 0.5, 0.9, 0.99])
def test_kepler_residual(e):
    for m in [0.0, 0.3, 1.0, 3.0, 5.5]:
        E = solve_kepler(m, e)
        assert E - e * math.sin(E) == pytest.approx(m, abs=1e-10)


def test_rejects_hyperbolic():
    with pytest.raises(ValueError):
        solve_kepler(1.0, 1.2)


def test_circular_orbit_speed_and_radius():
    a = 7000.0
    r, v = elements_to_rv(a, 0.0, math.radians(30), 0.4, 0.0, 1.2, MU)
    assert math.hypot(*r) == pytest.approx(a)
    assert math.hypot(*v) == pytest.approx(math.sqrt(MU / a))
    assert sum(ri * vi for ri, vi in zip(r, v)) == pytest.approx(0.0, abs=1e-9)


def test_perigee_radius_and_vis_viva():
    a, e = 8000.0, 0.2
    r, v = elements_to_rv(a, e, 0.5, 1.0, 2.0, 0.0, MU)
    assert math.hypot(*r) == pytest.approx(a * (1 - e))
    assert math.hypot(*v) ** 2 == pytest.approx(MU * (2 / math.hypot(*r) - 1 / a))


def test_true_anomaly_quadrants():
    assert eccentric_to_true(0.0, 0.3) == pytest.approx(0.0)
    assert abs(eccentric_to_true(math.pi, 0.3)) == pytest.approx(math.pi)
