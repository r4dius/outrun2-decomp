"""Import only digit outlines and advances from an updated owned TrueType font."""
import argparse
import copy
from pathlib import Path
from fontTools.ttLib import TTFont

ROOT=Path(__file__).resolve().parents[2]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--font',type=Path,default=ROOT/'outrun.ttf')
    parser.add_argument('--target',type=Path,default=ROOT/'assets/enhancements/fonts/outrun.ttf')
    args=parser.parse_args()
    source,target=TTFont(args.font),TTFont(args.target)
    if source['head'].unitsPerEm!=target['head'].unitsPerEm:
        raise ValueError('Both fonts must use the same units per em; no automatic resizing is applied')
    source_map,target_map=source.getBestCmap(),target.getBestCmap()
    for char in '0123456789':
        original,destination=source_map[ord(char)],target_map[ord(char)]
        glyph=source['glyf'][original]
        if glyph.isComposite():
            raise ValueError('Composite digit requires an explicit component import: '+char)
        target['glyf'][destination]=copy.deepcopy(glyph)
        target['hmtx'][destination]=source['hmtx'][original]
    target.save(args.target)
    print('Imported digits 0 through 9 with their own advances; all other glyphs retained.')


if __name__=='__main__':main()
