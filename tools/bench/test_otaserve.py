"""Checks otaserve.py: which images it serves, what it tells the operator to run, and the download count otaeach.py
overlaps the boards on. No board, no secrets. Run: python tools/bench/test_otaserve.py"""
import functools
import http.server
import os
import sys
import tempfile
import threading
import urllib.error
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import otaserve  # noqa: E402

FAILS = []


def check(name, ok, detail=""):
    print("%s %s %s" % ("ok  " if ok else "FAIL", name, detail))
    if not ok:
        FAILS.append(name)


def folder(**images):
    d = tempfile.mkdtemp()
    for name, text in images.items():
        with open(os.path.join(d, name + ".bin"), "wb") as f:
            f.write(b"\xe9" + bytes(3000) + text + bytes(3000))
    return d


def refuses(argv):
    try:
        otaserve.main(argv)
    except SystemExit as e:
        return str(e)
    return ""


def get(port, path):
    # Not through a proxy the environment may set: the server is on this machine.
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    try:
        with opener.open("http://127.0.0.1:%d%s" % (port, path), timeout=5) as r:
            return r.status, r.read()
    except urllib.error.HTTPError as e:
        return e.code, b""


def main():
    good = folder(node=b"lochraster_v2", gateway=b"GATEWAY CMD: NET")
    kinds = otaserve.images_in(good)
    check("lr2 and gateway known by their content", kinds == {"node.bin": "lr2", "gateway.bin": "gateway"}, str(kinds))

    # A D-AMP image under the name every Node is updated from.
    wrong = folder(node=b"damp")
    said = refuses(["--dir", wrong])
    check("--dir refuses an image of another board", "node.bin" in said and "not an lr2" in said, said)
    check("lr1 refused too", otaserve.refused(otaserve.images_in(folder(fallback=b"lochraster_v1"))) == ["fallback.bin"])
    check("an empty folder refused", "no .bin" in refuses(["--dir", tempfile.mkdtemp()]))
    node = os.path.join(good, "node.bin")
    check("--check says it by its exit code", otaserve.main(["--check", node]) == 0
          and otaserve.main(["--check", node, os.path.join(wrong, "node.bin")]) == 1)

    text = "\n".join(otaserve.commands(dict(kinds, **{"other.bin": None}), "10.0.0.2", 8070, "T"))
    check("never a line for every board at once", "NET *" not in text)
    radio = [x for x in text.splitlines() if "otaeach.py" in x]
    check("by radio only the lr2 image, one Node at a time", len(radio) == 1 and radio[0].endswith("/node.bin"),
          str(radio))
    check("each image's own USB line", all("OTA url=http://10.0.0.2:8070/%s token=T" % f in text
                                           for f in ("node.bin", "gateway.bin", "other.bin")))

    with open(os.path.join(good, "notes.txt"), "w", encoding="utf-8") as f:
        f.write("not an image")
    otaserve.Handler.images = kinds
    otaserve.Handler.log_message = lambda *a: None
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(otaserve.Handler, directory=good))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    port = server.server_address[1]
    check("nothing sent yet", get(port, "/done") == (200, b"0"))
    check("a missing image is a 404", get(port, "/fallback.bin")[0] == 404)
    check("only the checked images", get(port, "/notes.txt")[0] == 404 and get(port, "/")[0] == 404)
    check("a 404 is no download", get(port, "/done") == (200, b"0"))
    status, body = get(port, "/node.bin")
    with open(node, "rb") as f:
        check("the image whole", status == 200 and body == f.read())
    # The count goes up after the last byte left, so a client that has it all may ask a moment too early.
    done = b""
    for _ in range(50):
        done = get(port, "/done")[1]
        if done == b"1":
            break
    check("one download counted", done == b"1", str(done))
    server.shutdown()
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
