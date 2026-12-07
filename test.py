import pathlib
import subprocess
import sys
import tempfile

binary = pathlib.Path(sys.argv[1]).resolve()

with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    def wf(name, lines):
        p = root / name
        p.write_text("\n".join(map(str, lines)) + "\n", encoding="ascii")
        return p
    def run(tol, ref, tiles, status, tag=""):
        p = subprocess.run([binary,str(tol),ref,*tiles], text=True, capture_output=True)
        assert p.returncode == status, (p.stdout,p.stderr,p.returncode)
        assert tag in p.stdout + p.stderr, (tag,p.stdout,p.stderr)
        assert status != 2 or p.stdout == "", p.stdout
    ref = wf("ref", [2,0,0,-2,100,100])
    tile = wf("tile", [2,0,0,-2,116,94])
    run(0,ref,[tile],0,"col=8 row=3")
    run(0,ref,[wf("negative",[2,0,0,-2,84,106])],0,"col=-8 row=-3")
    run(.001,ref,[wf("near",[2,0,0,-2,116.001,94])],0,"aligned")
    run(.001,ref,[wf("half",[2,0,0,-2,117,94])],1,"off-grid-origin")
    run(.001,ref,[wf("basis",[2,0,0,-4,116,94])],1,"basis-mismatch")
    run(.001,ref,[wf("combined",[1,0,0,-2,117,94])],1,"basis-and-origin-mismatch")
    run(.001,ref,[wf("rot-away",[2,1,0,-2,116,94])],1,"basis-mismatch")
    rot = wf("rot-ref",[2,1,1,-2,10,20])
    run(.001,rot,[wf("rot",[2,1,1,-2,16,18])],0,"col=2 row=2")
    run(.001,ref,[tile,wf("invalid",[2,0,0,-2,116,"not-a-number"])],2,"expected finite")
    run(.001,ref,[wf("singular",[2,2,2,2,116,94])],2,"singular")
    run(.001,ref,[wf("extra",[2,0,0,-2,116,94,0])],2,"too many")
    run(.5,ref,[tile],2,"tolerance")
print("12 CLI scenarios passed")
