"""Parameters of the algorithms. Defaults are those of the command line."""

import os
from typing import Literal

from pydantic import BaseModel, ConfigDict, Field

MAX_THREADS = os.cpu_count() or 1

Shape = Literal[
    "triangle", "square", "pentagon", "heptagon", "ball", "flower", "ellipse", "bean"
]


class CommonParameters(BaseModel):
    model_config = ConfigDict(extra="forbid")

    iterations: int = Field(
        10,
        ge=-1,
        le=1000,
        description="Number of iterations. -1: until the energy stops decreasing.",
    )
    radius: float = Field(
        5, gt=0, le=50, description="Radius of the balance coefficient disk."
    )
    vradius: float = Field(5, gt=0, le=50, description="Radius of the validation disk.")
    alpha: float = Field(0.01, ge=0, description="Length penalization.")
    opt_band: int = Field(2, ge=1, le=20, description="Width of the optimization band.")
    tolerance: float = Field(
        -1,
        ge=-1,
        description="Stop if the energy changes less than this value. -1: never.",
    )
    neighborhood_size: int = Field(2, ge=0, le=20)
    neighborhood_type: Literal["morphology", "random"] = "morphology"
    n_threads: int = Field(min(4, MAX_THREADS), ge=1, le=MAX_THREADS)


class ShapeEvolutionParameters(CommonParameters):
    shape: Shape = "square"
    h: float = Field(0.25, ge=0.05, le=2, description="Grid step.")
    beta: float = Field(1.0, ge=0, description="Curvature penalization.")
    border: int = Field(20, ge=5, le=60, description="Margin around the shape.")


class SegmentationParameters(CommonParameters):
    radius: float = Field(
        6, gt=0, le=50, description="Radius of the balance coefficient disk."
    )
    vradius: float = Field(6, gt=0, le=50, description="Radius of the validation disk.")
    grabcut_iterations: int = Field(1, ge=1, le=50)
    data_weight_candidate: float = Field(0.5, ge=0)
    data_weight_validation: float = Field(0.5, ge=0)
    curvature_weight_candidate: float = Field(1.0, ge=0)
    curvature_weight_validation: float = Field(1.0, ge=0)
    validation_weight_mode: Literal[
        "automatic-correction-length-data",
        "automatic-correction-length",
        "automatic-correction-data",
        "manual",
    ] = Field(
        "automatic-correction-length-data",
        description="Validation weights scaled to the magnitude of the elastica.",
    )
