#!/usr/bin/env python3
import configparser
import ipaddress
import json
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIGHTS_CONFIG = ROOT / "config" / "lights.ini"
THEMES_CONFIG = ROOT / "config" / "themes.ini"
OUTPUT = ROOT / "main" / "gui" / "themes.h"


@dataclass(frozen=True)
class LightConfig:
    name: str
    model: str
    ip: tuple[int, int, int, int]


@dataclass(frozen=True)
class ThemeLight:
    name: str
    power: bool
    brightness: int
    red: int
    green: int
    blue: int


def read_ini(path: Path) -> configparser.ConfigParser:
    parser = configparser.ConfigParser(interpolation=None, strict=True)
    parser.optionxform = str
    try:
        with path.open(encoding="utf-8") as source:
            parser.read_file(source)
    except OSError as error:
        raise ValueError(f"Cannot read {path}: {error}") from error
    except configparser.Error as error:
        raise ValueError(f"Invalid INI file {path}: {error}") from error

    if parser.defaults():
        raise ValueError(f"{path}: DEFAULT values are not supported")
    return parser


def checked_values(
    parser: configparser.ConfigParser,
    section: str,
    expected_keys: set[str],
    path: Path,
) -> dict[str, str]:
    values = dict(parser.items(section, raw=True))
    actual_keys = set(values)
    missing = expected_keys - actual_keys
    unknown = actual_keys - expected_keys
    if missing:
        raise ValueError(
            f"{path}: [{section}] is missing key(s): {', '.join(sorted(missing))}"
        )
    if unknown:
        raise ValueError(
            f"{path}: [{section}] has unknown key(s): {', '.join(sorted(unknown))}"
        )
    return {key: value.strip() for key, value in values.items()}


def read_lights(path: Path) -> list[LightConfig]:
    parser = read_ini(path)
    if not parser.sections():
        raise ValueError(f"{path}: define at least one light section")
    if len(parser.sections()) != 2:
        raise ValueError(
            f"{path}: the current Tab5 layout requires exactly two light sections"
        )

    lights = []
    for name in parser.sections():
        values = checked_values(parser, name, {"ip", "model"}, path)
        if not values["model"]:
            raise ValueError(f"{path}: [{name}] model cannot be empty")
        try:
            address = ipaddress.IPv4Address(values["ip"])
        except ipaddress.AddressValueError as error:
            raise ValueError(
                f"{path}: [{name}] invalid IPv4 address {values['ip']!r}"
            ) from error
        lights.append(
            LightConfig(name, values["model"], tuple(int(part) for part in str(address).split(".")))
        )
    return lights


def parse_range(value: str, low: int, high: int, section: str, key: str) -> int:
    try:
        number = int(value, 10)
    except ValueError as error:
        raise ValueError(
            f"[{section}] {key} must be an integer from {low} to {high}, got {value!r}"
        ) from error
    if not low <= number <= high:
        raise ValueError(
            f"[{section}] {key} must be from {low} to {high}, got {number}"
        )
    return number


def read_themes(
    path: Path, lights: list[LightConfig]
) -> list[tuple[str, list[ThemeLight]]]:
    parser = read_ini(path)
    if not parser.sections():
        raise ValueError(f"{path}: define at least one theme section")

    light_names = {light.name for light in lights}
    grouped: dict[str, dict[str, ThemeLight]] = {}
    for section in parser.sections():
        if "." not in section:
            raise ValueError(
                f"{path}: [{section}] must be named ThemeName.LightName"
            )
        theme_name, light_name = section.rsplit(".", 1)
        if not theme_name or not light_name:
            raise ValueError(
                f"{path}: [{section}] must be named ThemeName.LightName"
            )
        if light_name not in light_names:
            raise ValueError(
                f"{path}: [{section}] references unknown light {light_name!r}"
            )

        values = checked_values(
            parser, section, {"power", "brightness", "color"}, path
        )
        if values["power"] not in {"on", "off"}:
            raise ValueError(f"{path}: [{section}] power must be 'on' or 'off'")

        brightness = parse_range(values["brightness"], 1, 100, section, "brightness")
        color_parts = [part.strip() for part in values["color"].split(",")]
        if len(color_parts) != 3:
            raise ValueError(
                f"{path}: [{section}] color must be three comma-separated integers"
            )
        red, green, blue = (
            parse_range(part, 0, 255, section, f"color[{index}]")
            for index, part in enumerate(color_parts)
        )

        group = grouped.setdefault(theme_name, {})
        group[light_name] = ThemeLight(
            light_name, values["power"] == "on", brightness, red, green, blue
        )

    themes = []
    for name, settings in grouped.items():
        missing = [light.name for light in lights if light.name not in settings]
        if missing:
            raise ValueError(
                f"{path}: theme {name!r} is missing light(s): {', '.join(missing)}"
            )
        themes.append((name, [settings[light.name] for light in lights]))
    return themes


def cpp_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=True)


def render_header(
    lights: list[LightConfig], themes: list[tuple[str, list[ThemeLight]]]
) -> str:
    lines = [
        "#pragma once",
        "#include <stdint.h>",
        "",
        "struct GeneratedLightConfig {",
        "  const char* name;",
        "  const char* model;",
        "  uint8_t ip[4];",
        "};",
        "",
        f"constexpr int GENERATED_LIGHT_COUNT = {len(lights)};",
        "",
        "struct ThemeLightSetting {",
        "  const char* lightName;",
        "  bool power;",
        "  uint8_t brightness;",
        "  uint8_t red;",
        "  uint8_t green;",
        "  uint8_t blue;",
        "};",
        "",
        "struct ThemeDefinition {",
        "  const char* name;",
        "  ThemeLightSetting lights[GENERATED_LIGHT_COUNT];",
        "};",
        "",
        "constexpr GeneratedLightConfig GENERATED_LIGHTS[GENERATED_LIGHT_COUNT] = {",
    ]
    for light in lights:
        address = ", ".join(str(part) for part in light.ip)
        lines.append(
            f"  {{{cpp_string(light.name)}, {cpp_string(light.model)}, {{{address}}}}},"
        )
    lines.extend(
        [
            "};",
            "",
            f"constexpr int GENERATED_THEME_COUNT = {len(themes)};",
            "constexpr ThemeDefinition GENERATED_THEMES[GENERATED_THEME_COUNT] = {",
        ]
    )
    for name, settings in themes:
        lines.append(f"  {{{cpp_string(name)}, {{")
        for setting in settings:
            power = "true" if setting.power else "false"
            lines.append(
                f"    {{{cpp_string(setting.name)}, {power}, {setting.brightness}, "
                f"{setting.red}, {setting.green}, {setting.blue}}},"
            )
        lines.append("  }},")
    lines.extend(["};", ""])
    return "\n".join(lines)


def generate(
    lights_path: Path = LIGHTS_CONFIG,
    themes_path: Path = THEMES_CONFIG,
    output_path: Path = OUTPUT,
) -> None:
    lights = read_lights(lights_path)
    themes = read_themes(themes_path, lights)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(render_header(lights, themes), encoding="utf-8")
    print(f"Wrote {output_path}")


def main() -> None:
    try:
        generate()
    except ValueError as error:
        raise SystemExit(str(error)) from error


if __name__ == "__main__":
    main()
