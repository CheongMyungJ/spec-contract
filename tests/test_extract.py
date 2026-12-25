"""The extractor must not lose a normative sentence, whatever the page layout does to it."""
from speccontract import extract as X

HEADER = "Example Specification"


def pages(*body):
    toc = "  1  Introduction ........ 2\n  2  Behaviour ........ 2\n"
    return [toc] + [f"{HEADER}\n\n{b}\n\n  {i}\n" for i, b in enumerate(body, 2)]


def run(monkeypatch, *body):
    pg = pages(*body)
    monkeypatch.setattr(X, "_pages", lambda pdf, layout: pg)
    return X.extract(None, 2, len(pg), HEADER)


def test_every_keyword_is_found_and_plain_text_is_not(monkeypatch):
    s = run(monkeypatch, "1  Introduction\n\nThis is background. The device shall stop. The host should wait.\n\n"
            "Support is mandatory. Writing is prohibited. A reset is not permitted here. The marshall sleeps.")
    assert [x["kw"] for x in s] == ["shall", "should", "mandatory", "prohibited", "prohibited"]
    assert {x["section"] for x in s} == {"1"} and [x["id"] for x in s][:2] == ["S1-01", "S1-02"]


def test_every_strength_of_a_sentence_is_kept():
    says = {"The device shall stop.": "must", "It shall stop and may restart.": "must may", "The host should wait.": "should", "Checks are not required.": "may",
            "A reset is not permitted.": "must", "Only a reset is allowed.": "must may", "Support is required.": "must", "Although strongly encouraged, it is not required.": "should may",
            "The marshall sleeps.": ""}
    assert {s: " ".join(X.strengths(s)) for s in says} == says


def test_sentence_split_over_lines_and_pages_is_joined(monkeypatch):
    s = run(monkeypatch, "2  Behaviour\n\nIf the queue is full and no entry can be released in time, the controller", "shall report an error (e.g. the first one) to the host.")
    assert len(s) == 1 and s[0]["text"].endswith("to the host.") and s[0]["page"] == 2


def test_list_belongs_to_the_sentence_that_introduces_it(monkeypatch):
    s = run(monkeypatch, "2  Behaviour\n\nWhen a reset occurs the controller shall:\n  a) delete all queues;\n  b) clear the ready bit; and\n  c) stop.\n\nDone.")
    assert len(s) == 1 and s[0]["items"] == 3 and "clear the ready bit" in s[0]["text"]


def test_same_wording_has_the_same_hash_and_different_ids(monkeypatch):
    s = run(monkeypatch, "2  Behaviour\n\nThis field shall be cleared.\n\nOther text.\n\nThis field shall be  cleared.")
    assert len(s) == 2 and s[0]["sha256"] == s[1]["sha256"] and s[0]["id"] != s[1]["id"]


def test_capitalised_keyword_and_repeated_lead_ins(monkeypatch, tmp_path):
    body = ("2  Behaviour\n\nRevision: Shall be set to 01h.\n\nThe device shall set the header:\n  a) type to 03h; and\n  b) size to 1.\n\n"
            "Some text in between.\n\nThe device shall set the header:\n  a) type to 04h; and\n  b) size to 2.\n\nMandatory  Optional")
    s = run(monkeypatch, body)
    assert [x["kw"] for x in s] == ["shall"] * 3
    assert "03h" in s[1]["text"] and "04h" in s[2]["text"] and "03h" not in s[2]["text"]
    rest = X.uncovered(None, 2, 2, HEADER, s)
    assert len(rest) == 1 and "[Mandatory]" in rest[0]
