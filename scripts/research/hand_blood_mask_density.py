"""BC1 mask endpoint scaling for hand-only blood coverage experiments.

Preserves all sixteen palette indices and the BC1 opacity mode. Applying this
to a complete texture requires a separately verified hand-region/mip stencil.
"""
import struct


def scale_mask_block(block: bytes, numerator: int = 65, denominator: int = 100) -> bytes:
    if len(block) != 8 or not 0 < numerator <= denominator:
        raise ValueError('Expected one BC1 block and a positive scale no greater than one')
    c0, c1, indices = struct.unpack('<HHI', block)

    def endpoint(value: int) -> int:
        result = 0
        for shift, maximum in ((11, 31), (5, 63), (0, 31)):
            component = value >> shift & maximum
            scaled = (component * numerator + denominator // 2) // denominator
            if component:
                scaled = max(1, scaled)  # Do not introduce a new zero endpoint component.
            result |= scaled << shift
        return result

    a, b = endpoint(c0), endpoint(c1)
    if c0 > c1 and a <= b:
        a = b + 1  # Preserve opaque four-color mode after quantization.
    elif c0 <= c1 and a > b:
        b = a  # Endpoint rounding must not turn transparency into opaque color.
    if (a > b) != (c0 > c1):
        raise ValueError('BC1 palette mode changed')
    return struct.pack('<HHI', a, b, indices)
