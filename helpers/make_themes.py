#!/usr/bin/env python3
import configparser
import ipaddress
import json
import re
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIGHTS_CONFIG = ROOT / "config" / "lights.ini"
THEMES_DIR = ROOT / "config" / "themes"
OUTPUT = ROOT / "main" / "gui" / "themes.h"
LEVEL_NAMES = ("OFF", "LOW", "MEDIUM", "HIGH", "MAX")
LEVEL_VALUES = {name: index for index, name in enumerate(LEVEL_NAMES)}
THEME_FILENAME = re.compile(r"^(\d{2})-.+\.ini$")


@dataclass(frozen=True)
class LightConfig:
    name: str
    model: str
    ip: tuple[int, int, int, int]


@dataclass(frozen=True)
class ThemeLight:
    name: str
    level: int
    red: int
    green: int
    blue: int


@dataclass(frozen=True)
class Theme:
    name: str
    lights: list[ThemeLight]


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
    if set(parser.sections()) != {"Tower", "Lamp"}:
        raise ValueError(f"{path}: light sections must be [Tower] and [Lamp]")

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
        octets = tuple(int(part) for part in str(address).split("."))
        lights.append(LightConfig(name, values["model"], octets))
    return lights


def parse_range(value: str, low: int, high: int, context: str, key: str) -> int:
    try:
        number = int(value, 10)
    except ValueError as error:
        raise ValueError(
            f"{context} {key} must be an integer from {low} to {high}, got {value!r}"
        ) from error
    if not low <= number <= high:
        raise ValueError(
            f"{context} {key} must be from {low} to {high}, got {number}"
        )
    return number


def read_themes(path: Path, lights: list[LightConfig]) -> list[Theme]:
    files = sorted(path.glob("*.ini"), key=lambda item: item.name)
    if not files:
        raise ValueError(f"{path}: no theme .ini files found")

    prefixes: dict[str, Path] = {}
    light_names = {light.name for light in lights}
    themes = []
    for theme_path in files:
        match = THEME_FILENAME.fullmatch(theme_path.name)
        if match is None:
            raise ValueError(
                f"{theme_path}: filename must start with a two-digit prefix "
                "followed by '-'; for example, 01-relax.ini"
            )
        prefix = match.group(1)
        if prefix in prefixes:
            raise ValueError(
                f"{theme_path}: duplicate theme prefix {prefix!r} "
                f"(already used by {prefixes[prefix].name})"
            )
        prefixes[prefix] = theme_path

        parser = read_ini(theme_path)
        if "theme" not in parser:
            raise ValueError(f"{theme_path}: missing [theme] section")
        theme_values = checked_values(parser, "theme", {"name"}, theme_path)
        name = theme_values["name"]
        if not name:
            raise ValueError(f"{theme_path}: [theme] name cannot be empty")
        if len(name) > 12:
            raise ValueError(
                f"{theme_path}: [theme] name must be at most 12 characters"
            )

        sections = set(parser.sections())
        unknown_sections = sections - light_names - {"theme"}
        if unknown_sections:
            raise ValueError(
                f"{theme_path}: unknown section(s): "
                f"{', '.join(sorted(unknown_sections))}"
            )
        missing = light_names - sections
        if missing:
            raise ValueError(
                f"{theme_path}: missing light section(s): "
                f"{', '.join(sorted(missing))}"
            )

        settings = []
        for light in lights:
            values = checked_values(
                parser, light.name, {"level", "color"}, theme_path
            )
            if values["level"] not in LEVEL_VALUES:
                raise ValueError(
                    f"{theme_path}: [{light.name}] level must be one of "
                    f"{', '.join(LEVEL_NAMES)}, got {values['level']!r}"
                )

            color_parts = [part.strip() for part in values["color"].split(",")]
            context = f"{theme_path}: [{light.name}]"
            if len(color_parts) != 3:
                raise ValueError(
                    f"{context} color must be three comma-separated integers"
                )
            red, green, blue = (
                parse_range(part, 0, 255, context, f"color[{index}]")
                for index, part in enumerate(color_parts)
            )
            settings.append(
                ThemeLight(
                    light.name, LEVEL_VALUES[values["level"]], red, green, blue
                )
            )

        themes.append(Theme(name, settings))
    return themes


def cpp_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=True)


def render_header(
    lights: list[LightConfig], themes: list[Theme]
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
        "  uint8_t level;",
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
    for theme in themes:
        lines.append(f"  {{{cpp_string(theme.name)}, {{")
        for setting in theme.lights:
            lines.append(
                f"    {{{cpp_string(setting.name)}, {setting.level}, "
                f"{setting.red}, {setting.green}, {setting.blue}}},"
            )
        lines.append("  }},")
    lines.extend(["};", ""])
    return "\n".join(lines)


def generate(
    lights_path: Path = LIGHTS_CONFIG,
    themes_path: Path = THEMES_DIR,
    output_path: Path = OUTPUT,
) -> None:
    lights = read_lights(lights_path)
    themes = read_themes(themes_path, lights)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(render_header(lights, themes), encoding="utf-8")
    print("Themes (file order): " + ", ".join(theme.name for theme in themes))
    print(f"Wrote {output_path}")


def main() -> None:
    try:
        generate()
    except ValueError as error:
        raise SystemExit(str(error)) from error


if __name__ == "__main__":
    main()
