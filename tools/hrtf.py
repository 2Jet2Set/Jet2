"""Makes host/hrtf.h, the table of the head's filters the headphone output of host/spatial.cpp places a sound with.

    python tools/hrtf.py FOLDER            writes host/hrtf.h
    python tools/hrtf.py FOLDER --report   measures what the table loses, and writes nothing

FOLDER holds the responses of the two ears of a KEMAR dummy head to a loudspeaker at 710 places around it, which
Gardner and Martin measured at the MIT Media Lab in 1994: the set equalized to the diffuse field (the folders elev-40
to elev90, a stereo file of 128 samples at 44.1 kHz for each place on the right half, the left half being its mirror).

What is done to a response for the table:

- Its level over frequency is taken alone and its delay apart. The level is made a minimum phase response (the
  shortest filter with that level: its energy is at its start). Two such filters can be mixed for a place between
  them without the comb that two delayed copies of a sound make, and a short filter holds one.
- The delay of the far ear behind the near one is not kept for each place: it is that of a sound going round a
  sphere, DELAY times (asin x + x) for a source whose direction has x of its length to the side, with the one DELAY
  that fits the delays measured best (they are where each ear's response begins). It comes out as a sphere of 8.7 cm,
  and the measured delays lie 18 microseconds from it in the mean.
- Below 400 Hz the measurement falls away (its loudspeaker did), where a head does nothing to a sound: there the level
  goes to the average's in a straight line, by 0 Hz. Above 15 kHz, where it falls away again, the level stays what it
  was at 15 kHz.
- The tone of a place is set apart from the difference between its two ears. The difference is kept whole: it is
  what says how far to a side a sound is, with the delay. The tone is the power of the two ears together, which this
  head has 13 dB down at 8 kHz for a sound straight ahead (its outer ear's notch): heard through another's ears that is
  a dull sound more than a sound in front, and most of the game's sounds are in front of the camera. So the tone is
  taken against that of straight ahead, smoothed over an octave, and COLOUR of it is kept (in dB). A sound straight
  ahead then has no tone of its own and half the power in each ear, exactly what the stereo output gives a sound
  panned to the middle; one behind is duller above 3 kHz and one at a side or above brighter, by half of what the
  head measured does.
- It is brought to 48 kHz, the mixer's rate, and to a grid of every AZIMUTH_STEP degrees at each of the fourteen
  elevations measured, from the two measurements beside each point.
"""
import sys
import wave
from pathlib import Path
import numpy as np

RATE_IN, RATE = 44100, 48000
ELEVATIONS = list(range(-40, 100, 10))
AZIMUTH_STEP = 10
TAPS = 48
SIZE = 4096                      # of the transforms, at 48 kHz
LOW, HIGH = 400.0, 15000.0       # the measurement is trusted between these
COLOUR = 0.5                     # how much of a place's tone, against straight ahead's, is kept
SCALE = 16384                    # a response's sample in the table is this times its value
ROOT = Path(__file__).resolve().parent.parent


def load(folder):
    """{(elevation, azimuth): (left ear, right ear)} of the right half, the source azimuth degrees to the right."""
    data = {}
    for el in ELEVATIONS:
        for path in sorted((folder / f'elev{el}').glob('H*a.wav')):
            az = int(path.name[len(f'H{el}e'):-5])
            with wave.open(str(path)) as w:
                raw = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2) / 32768.0
            data[(el, az)] = raw[:, 0].copy(), raw[:, 1].copy()
    if len(data) != 368:
        sys.exit(f'{folder}: {len(data)} responses, not the 368 of the set')
    return data


def onset(h, up=16):
    """Where a response begins, in samples: the first point at 15% of its peak, read between the samples."""
    spectrum = np.zeros(len(h) * up // 2 + 1, complex)
    spectrum[:len(h) // 2 + 1] = np.fft.rfft(h)
    fine = np.abs(np.fft.irfft(spectrum))
    return np.argmax(fine >= 0.15 * fine.max()) / up


def level(h):
    """A response's level in dB at the 48 kHz transform's frequencies, kept between LOW and HIGH (see above)."""
    freqs = np.fft.rfftfreq(SIZE, 1 / RATE)
    measured = np.abs(np.fft.rfft(h, 8192))
    db = 20 * np.log10(np.maximum(np.interp(freqs, np.fft.rfftfreq(8192, 1 / RATE_IN), measured), 1e-5))
    return freqs, db


def shape(freqs, db, reference):
    """The level relative to the diffuse field's (reference, dB), with the two ends the measurement does not have."""
    out = db - reference
    at_low, at_high = np.interp(LOW, freqs, out), np.interp(HIGH, freqs, out)
    out = np.where(freqs < LOW, at_low * freqs / LOW, out)
    return np.where(freqs > HIGH, at_high, out)


def minimum_phase(db, taps=None):
    """The minimum phase response with this level (dB at the transform's frequencies): the level's logarithm, with the
    part of its cepstrum that lies before time zero folded onto the part after."""
    cepstrum = np.fft.irfft(db * (np.log(10) / 20))
    cepstrum[1:SIZE // 2] *= 2
    cepstrum[SIZE // 2 + 1:] = 0
    h = np.fft.irfft(np.exp(np.fft.rfft(cepstrum)))
    return h if taps is None else h[:taps]


def together(near, far):
    """The power of the two ears together, in dB against half in each."""
    return 10 * np.log10((10 ** (near / 10) + 10 ** (far / 10)) / 2)


def smooth(freqs, db):
    """A level averaged over the octave about each frequency."""
    total = np.concatenate([[0], np.cumsum(db)])
    first = np.searchsorted(freqs, freqs / np.sqrt(2), 'left')
    last = np.maximum(np.searchsorted(freqs, freqs * np.sqrt(2), 'right'), first + 1)
    return (total[last] - total[first]) / (last - first)


def tone(freqs, places, colour=COLOUR):
    """The places with their tone against straight ahead's, smoothed, and colour of it (see above)."""
    ahead = smooth(freqs, together(*places[(0, 0)][:2]))
    out = {}
    for place, (near, far, delay) in places.items():
        both = together(near, far)
        change = colour * (smooth(freqs, both) - ahead) - both
        out[place] = near + change, far + change, delay
    return out


def prepare(data, colour=COLOUR):
    """Each place's (near ear's level, far ear's level, delay in microseconds), the levels in dB against half the
    power in each ear for a sound straight ahead, and the frequencies they are at. colour None: the levels as measured,
    against the diffuse field's."""
    levels = {}
    power, weight = 0, 0
    for (el, az), ears in data.items():
        ring = sum(1 for e, a in data if e == el)
        share = np.cos(np.radians(el)) / ring if el < 90 else np.radians(5) ** 2 / 4   # the solid angle it stands for
        for h in ears:
            freqs, db = level(h)
            power = power + share * 10 ** (db / 10)
            weight += share
        levels[(el, az)] = [level(h)[1] for h in ears]
    band = (freqs >= LOW) & (freqs <= HIGH)
    reference = 10 * np.log10(np.mean(power[band]) / weight)   # one number: the set is flat between LOW and HIGH
    places = {}
    for (el, az), (left, right) in levels.items():
        delay = (onset(data[(el, az)][0]) - onset(data[(el, az)][1])) / RATE_IN * 1e6
        places[(el, az)] = shape(freqs, right, reference), shape(freqs, left, reference), delay
    return freqs, places if colour is None else tone(freqs, places, colour)


def at(places, el, azimuth):
    """A ring's levels and delay at any azimuth from 0 to 180, from the two measurements beside it."""
    azs = sorted(a for e, a in places if e == el)
    if len(azs) == 1:
        return places[(el, azs[0])]
    azimuth = min(max(azimuth, azs[0]), azs[-1])   # (the ring at 50 degrees ends at 176)
    upper = next(i for i, a in enumerate(azs) if a >= azimuth)
    lower = max(upper - 1, 0)
    if upper == lower:
        return places[(el, azs[upper])]
    t = (azimuth - azs[lower]) / (azs[upper] - azs[lower])
    a, b = places[(el, azs[lower])], places[(el, azs[upper])]
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def table(places, taps=TAPS, step=AZIMUTH_STEP):
    """The table's filters [elevation][azimuth][ear][tap]."""
    count = 180 // step + 1
    filters = np.zeros((len(ELEVATIONS), count, 2, taps))
    for e, el in enumerate(ELEVATIONS):
        for a in range(count):
            near, far, _ = at(places, el, a * step)
            if a == 0 or a * step == 180:   # in the middle the two ears are one
                near = far = (near + far) / 2
            filters[e, a, 0] = minimum_phase(near, taps)
            filters[e, a, 1] = minimum_phase(far, taps)
    return filters * np.sqrt(0.5)


def sides(el, az):
    """(asin x + x) of a place, x the part of its direction that is to the side."""
    x = np.cos(np.radians(el)) * np.sin(np.radians(az))
    return np.arcsin(x) + x


def delay_fit(places):
    """DELAY, in microseconds, and how far the measured delays are from it (mean and worst)."""
    x = np.array([sides(el, az) for el, az in places])
    measured = np.array([p[2] for p in places.values()])
    fit = (x * measured).sum() / (x * x).sum()
    return fit, np.sqrt(((measured - fit * x) ** 2).mean()), np.abs(measured - fit * x).max()


def lookup(filters, el, azimuth, step=AZIMUTH_STEP):
    """What host/spatial.cpp reads for a direction: the four filters about it, mixed."""
    e = min(max((el - ELEVATIONS[0]) / 10, 0), len(ELEVATIONS) - 1)
    a = azimuth / step
    e0, a0 = min(int(e), len(ELEVATIONS) - 2), min(int(a), filters.shape[1] - 2)
    te, ta = e - e0, a - a0
    mix = lambda t: (t[e0, a0] * (1 - ta) + t[e0, a0 + 1] * ta) * (1 - te) + (t[e0 + 1, a0] * (1 - ta) + t[e0 + 1, a0 + 1] * ta) * te
    return mix(filters)


def report(data):
    freqs, places = prepare(data)
    band = (freqs >= 100) & (freqs <= 16000)
    weight = 1 / np.maximum(freqs[band], 1)   # equal weight to each octave
    weight /= weight.sum()

    def difference(h, db):   # RMS of the level's error in dB, over the octaves from 100 Hz to 16 kHz
        got = 20 * np.log10(np.maximum(np.abs(np.fft.rfft(h, SIZE)), 1e-5)) + 10 * np.log10(2)
        return np.sqrt((weight * (got[band] - db[band]) ** 2).sum())

    filters = table(places)
    centres = (250, 500, 1000, 2000, 3000, 4000, 5000, 6300, 8000, 10000, 12500, 16000)

    def thirds(h):   # a filter's power in the third octave about each of centres
        power = np.abs(np.fft.rfft(h, SIZE)) ** 2
        return np.array([power[(freqs >= c / 2 ** (1 / 6)) & (freqs < c * 2 ** (1 / 6))].mean() for c in centres])

    print('the two ears together, dB against half the power in each, in the third octaves about')
    print('            ' + ' '.join('%5d' % c for c in centres))
    measured = prepare(data, None)[1]
    for name, el, az in (('ahead', 0, 0), ('measured', 0, 0), ('ahead low', -20, 0), ('30 right', 0, 30), ('right', 0, 90), ('measured', 0, 90),
                         ('150 right', 0, 150), ('behind', 0, 180), ('measured', 0, 180), ('40 up', 40, 0), ('above', 90, 0)):
        if name == 'measured':
            near, far, _ = at(measured, el, az)
            got = (thirds(minimum_phase(near)) + thirds(minimum_phase(far))) / 2
        else:
            ears = lookup(filters, el, az)
            got = thirds(ears[0]) + thirds(ears[1])
        print('  %-9s ' % name + ' '.join('%+5.1f' % v for v in 10 * np.log10(got)))
    print('each ear of a sound at the right, the near and the far, and as measured:')
    ears = lookup(filters, 0, 90)
    near, far, _ = at(measured, 0, 90)
    for h in (ears[0], ears[1], minimum_phase(near) * np.sqrt(0.5), minimum_phase(far) * np.sqrt(0.5)):
        print('            ' + ' '.join('%+5.1f' % v for v in 10 * np.log10(2 * thirds(h))))
    print('the largest sample of a filter: %.3f' % np.abs(filters).max())
    print('\nwhat a filter of so many taps loses (RMS dB, mean and worst of all the places measured):')
    for taps in (24, 32, 48, 64, 96):
        errors = [difference(minimum_phase(db, taps) * np.sqrt(0.5), db) for near, far, _ in places.values() for db in (near, far)]
        print('  %2d taps: %.2f  %.2f' % (taps, np.mean(errors), np.max(errors)))
    print('\nwhat the grid loses at the places measured between its points (RMS dB, mean and worst):')
    for step in (5, 10, 15, 30):
        f = table(places, TAPS, step)
        errors = []
        for (el, az), (near, far, delay) in places.items():
            got = lookup(f, el, az, step)
            errors += [difference(got[0], near), difference(got[1], far)]
        print('  %2d degrees, %d taps: %.2f  %.2f' % (step, TAPS, np.mean(errors), np.max(errors)))
    fit, mean, worst = delay_fit(places)
    print('\nDELAY %.1f us (a sphere of %.2f cm); the measured delays are %.1f us from it in the mean, %.0f at the worst' % (
        fit, fit * 1e-6 * 343 * 100, mean, worst))
    print('the delay of the far ear at ear level, us, measured and by DELAY:')
    for az in range(0, 181, 30):
        print('  %3d: %4.0f  %4.0f' % (az, at(places, 0, az)[2], fit * sides(0, az)))
    print('\nthe level of each ear, dB, of a sound at ear level (near, far) at 500 Hz, 2 kHz, 6 kHz:')
    for az in range(0, 181, 30):
        near, far, _ = at(places, 0, az)
        print('  %3d: ' % az + '   '.join('%+5.1f %+5.1f' % (near[np.argmin(np.abs(freqs - f))], far[np.argmin(np.abs(freqs - f))]) for f in (500, 2000, 6000)))


def write(data):
    freqs, places = prepare(data)
    filters = table(places)
    count = filters.shape[1]
    if np.abs(filters).max() * SCALE >= 32767:
        sys.exit('a filter does not fit the table\'s scale')
    lines = [
        '// The head\'s filters for the headphone output (host/spatial.cpp): made by tools/hrtf.py, which says from what and how.',
        '// A filter for each ear of a source at each of ELEVATIONS elevations (from ELEVATION_FIRST degrees, below, up to',
        '// straight above, every ELEVATION_STEP) and AZIMUTHS azimuths (from straight ahead round the right side to straight',
        '// behind, every AZIMUTH_STEP degrees): the ear on the source\'s side, then the far one, TAPS samples at 48 kHz, each',
        '// SCALE times its value. A source on the left has the two ears the other way round. The far ear hears a source',
        '// DELAY microseconds times (asin x + x) after the near one, x being the part of its direction that is to the side.',
        '#pragma once',
        'namespace hrtf {',
        f'constexpr int TAPS = {TAPS}, ELEVATIONS = {len(ELEVATIONS)}, AZIMUTHS = {count};',
        f'constexpr float ELEVATION_FIRST = {ELEVATIONS[0]}.0f, ELEVATION_STEP = 10.0f, AZIMUTH_STEP = {AZIMUTH_STEP}.0f, SCALE = {SCALE}.0f;',
        f'constexpr float DELAY = {delay_fit(places)[0]:.1f}f;',
        'static const short FILTERS[ELEVATIONS][AZIMUTHS][2][TAPS] = {',
    ]
    for e in range(len(ELEVATIONS)):
        lines.append('{')
        for a in range(count):
            ears = ['{' + ','.join(str(int(round(v * SCALE))) for v in filters[e, a, ear]) + '}' for ear in range(2)]
            lines.append('{' + ',\n '.join(ears) + '},')
        lines.append('},')
    lines += ['};', '}', '']
    path = ROOT / 'host' / 'hrtf.h'
    path.write_text('\n'.join(lines), newline='\n')
    print(f'{path}: {len(ELEVATIONS)} x {count} places, {TAPS} taps, {path.stat().st_size // 1024} KB')


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    measured = load(Path(sys.argv[1]))
    report(measured) if '--report' in sys.argv else write(measured)
