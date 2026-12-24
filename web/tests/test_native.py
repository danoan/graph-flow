"""Reference values: those of modules/*/test/src/test-golden.cpp, and of the
command line applications."""

import numpy as np
import pytest
from conftest import ROOT
from graph_flow_web import _native
from graph_flow_web.parameters import SegmentationParameters, ShapeEvolutionParameters


def evolve(**parameters):
    steps = []
    _native.shape_evolution(
        on_iteration=lambda i, e, m: steps.append((e, np.count_nonzero(m))),
        **ShapeEvolutionParameters(**parameters).model_dump(),
    )
    return steps


def segment(path, rng_state=0xFFFFFFFF, **parameters):
    steps = []
    gco = _native.read_grabcut_object(str(path))
    _native.segmentation(
        gco["image"],
        gco["seeds"],
        lambda i, e, m: steps.append((e, np.count_nonzero(m))),
        rng_state=rng_state,
        **SegmentationParameters(**parameters).model_dump(),
    )
    return steps


def test_shape_evolution_golden():
    steps = evolve(shape="flower", h=0.5, iterations=6)
    expected = [
        (14.7727368923, 7481),
        (11.4711312043, 8489),
        (8.78397227656, 8886),
        (7.67395201113, 7957),
        (7.12893385827, 8316),
        (6.69893869768, 8661),
        (6.03364917249, 9016),
    ]
    assert [s[1] for s in steps] == [s[1] for s in expected]
    assert [s[0] for s in steps] == pytest.approx([s[0] for s in expected], rel=1e-6)


def test_segmentation_golden():
    steps = segment(
        ROOT / "modules/contour-correction/test/input/coala.xml",
        rng_state=1,
        iterations=3,
        radius=5,
        vradius=5,
        validation_weight_mode="manual",
        data_weight_validation=0.001,
        curvature_weight_candidate=0.5,
        curvature_weight_validation=0.5,
    )
    expected = [
        (1548.67242542, 50270),
        (1505.99964759, 50171),
        (1501.44474821, 47488),
        (1498.49534095, 44938),
    ]
    assert [s[1] for s in steps] == [s[1] for s in expected]
    assert [s[0] for s in steps] == pytest.approx([s[0] for s in expected], rel=1e-6)


@pytest.mark.parametrize(
    "sample, expected",
    [("coala", [825.6636, 794.1240, 785.5488, 784.4396])],
)
def test_automatic_weights_equal_command_line(sample, expected):
    """Energies written by gf-segmentation -i3 with its default parameters."""
    steps = segment(ROOT / f"input/pre-processed/{sample}.xml", iterations=3)
    assert [s[0] for s in steps] == pytest.approx(expected, abs=1e-4)


def test_exception_interrupts_the_evolution():
    calls = []

    def stop(iteration, energy, mask):
        calls.append(iteration)
        raise KeyError("stop")

    with pytest.raises(KeyError):
        _native.shape_evolution(
            on_iteration=stop, **ShapeEvolutionParameters().model_dump()
        )
    assert calls == [0]


def test_shape_is_not_a_path():
    parameters = ShapeEvolutionParameters().model_dump() | {"shape": "/etc/passwd"}
    with pytest.raises(ValueError, match="Unknown shape"):
        _native.shape_evolution(on_iteration=print, **parameters)
