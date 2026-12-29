"""What the names in src/places.h mean, for gtmap of the modkit. The names here are those of its engine.py."""

PREFIX = {
    "defrender_": "i_defrender",
    "technique_": "technique",
    "effect_": "effect",
    "inputs_": "inputs",
    "input_": "input",
    "render_": "i_render",
}
SIZES = {"input_size": "input"}
POINTEE = {
    ("inputs", "inputs_list"): "input",
}
RETURNS = {}
PARAMS = {
    "draw_technique": {1: "technique"},
    "find_input": {0: "inputs"},
    "pacer_set_mode": {0: "pacer"},
}
ADDRESS = {
    "draw_technique": "adv_render",
    "find_input": "basic_render",
    "pacer_set_mode": "basic_render",
}
