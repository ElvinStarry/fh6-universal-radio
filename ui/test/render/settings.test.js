import { describe, it, expect, beforeEach } from "vitest";
import { renderSettings, collectSettings } from "../../dist/js/render/settings.js";

beforeEach(() => {
  document.body.innerHTML = '<form id="f"></form>';
});

const form = () => document.getElementById("f");

describe("renderSettings", () => {
  it("builds every section and the right field types", () => {
    renderSettings(form(), {
      general: { port: 8420 },
      local_files: { enabled: true },
      playback: { equalizer_bands: [1, 2, 3, 4, 5], race_start_playback: "restart" },
    });
    expect(form().querySelectorAll("fieldset").length).toBe(9);
    expect(form().querySelector("#f-general-port").value).toBe("8420");
    expect(form().querySelector("#f-local_files-enabled").checked).toBe(true);

    const select = form().querySelector("#f-playback-race_start_playback");
    expect(select.tagName).toBe("SELECT");
    expect(select.value).toBe("restart");

    const bands = form().querySelectorAll('.field.bands input[type="range"]');
    expect(bands.length).toBe(5);
    expect(bands[2].value).toBe("3");
    expect([...bands].map(b => b.getAttribute("aria-label"))).toEqual([
      "60 Hz",
      "250 Hz",
      "1 kHz",
      "4 kHz",
      "12 kHz",
    ]);
  });

  it("EQ slider updates its dB readout on input", () => {
    renderSettings(form(), { playback: { equalizer_bands: [0, 0, 0, 0, 0] } });
    const range = form().querySelector('.field.bands input[type="range"]');
    range.value = "2.5";
    range.dispatchEvent(new Event("input"));
    expect(range.nextElementSibling.textContent).toBe("2.5 dB");
  });
});

describe("collectSettings", () => {
  it("collects a fractional online radio prebuffer duration", () => {
    renderSettings(form(), { online_radio: { prebuffer_seconds: 2 } });
    const input = form().querySelector("#f-online_radio-prebuffer_seconds");
    expect(input.value).toBe("2");
    expect(input.step).toBe("any");
    input.value = "0.5";
    expect(collectSettings(form()).online_radio.prebuffer_seconds).toBe(0.5);
  });

  it("accepts and collects fractional ring buffer sizes", () => {
    renderSettings(form(), { general: { ring_buffer_mb: 0.5 } });
    const input = form().querySelector("#f-general-ring_buffer_mb");
    expect(input.value).toBe("0.5");
    expect(input.step).toBe("any");
    input.value = "0.25";
    expect(collectSettings(form()).general.ring_buffer_mb).toBe(0.25);
  });

  it("collects typed values and the full EQ band array", () => {
    renderSettings(form(), {
      general: { port: 8420 },
      audio: { output_gain: 0.5 },
      local_files: { enabled: false },
      playback: { equalizer_bands: [0, 0, 0, 0, 0] },
    });
    form().querySelector("#f-local_files-enabled").checked = true;
    form().querySelector("#f-general-port").value = "9000";
    form().querySelectorAll('.field.bands input[type="range"]')[0].value = "3";

    const patch = collectSettings(form());
    expect(patch.local_files.enabled).toBe(true);
    expect(patch.general.port).toBe(9000);
    expect(patch.audio.output_gain).toBe(0.5);
    expect(patch.playback.equalizer_bands).toEqual([3, 0, 0, 0, 0]);
  });
});
