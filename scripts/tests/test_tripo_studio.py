"""Offline checks for Aquila's Studio requests. No provider traffic."""
import json
from pathlib import Path
import sys
import tomllib
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts/ship-art-review"))
from tripo_studio import request


class StudioTests(unittest.TestCase):
    def test_clients(self):
        endpoint = "https://msapi.tripo3d.ai/mcp"
        servers = tomllib.loads((ROOT / ".codex/config.toml").read_text())["mcp_servers"]
        self.assertEqual(servers["tripo-studio"], {"url": endpoint})
        for file in (".mcp.json", ".cursor/mcp.json"):
            servers = json.loads((ROOT / file).read_bytes())["mcpServers"]
            self.assertEqual(servers["tripo-studio"], {"type": "http", "url": endpoint})

    def test_studio_views(self):
        views = dict(front="first", left="second", back="third")
        req = request(views, intent="offline-test")
        self.assertEqual(req["tool"], "tripo_multiview_to_model")
        self.assertEqual(req["arguments"], dict(views, idempotency_key="offline-test",
                         family="hd", model_version="v3.5-20261108", geometry_quality="detailed",
                         face_limit=5000000, texture=True, texture_quality="detailed", pbr=True, quad=False))
        self.assertEqual(req, request(views, intent="offline-test"))

    def test_text_verbatim(self):
        prompt = "  Polar survey craft\nwith landing gear.  "
        result = request({"prompt_text": prompt}, intent="text")
        self.assertEqual(result["tool"], "tripo_text_to_model")
        self.assertEqual(result["arguments"]["prompt_text"], prompt)

    def test_untextured_image(self):
        for field in ("image_key", "image_id"):
            result = request({field:"image"}, intent="example", quality="standard", texture="none")
            self.assertEqual(result["tool"], "tripo_image_to_model")
            args = result["arguments"]
            self.assertEqual(args["face_limit"], 2000000)
            self.assertFalse(args["texture"])
            self.assertFalse(args.keys() & {"pbr", "texture_quality", "delight"})

    def test_reject_bad_requests(self):
        for inputs in ({}, {"front":"one"}, {"image_id":"x"*37}, {"prompt_text":"a"*2001},
                       {"image_key":"C:/file.png"}, {"image_key":"https://invalid.example"},
                       {"front":"first","left":"second","quad":True}, {"image_id":"a","image_key":"b"}):
            with self.subTest(fields=list(inputs)), self.assertRaises(ValueError):
                request(inputs, intent="offline-test")
        with self.assertRaises(ValueError):
            request({"prompt_text":"test"}, intent="")
