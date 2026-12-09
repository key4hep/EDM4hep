"""Python module for the EDM4HEP datamodel and utilities."""

import sys

from .__version__ import __version__
from ._build_config import EDM4HEP_HAS_RDF
import ROOT

if ROOT.gSystem.Load("libedm4hepDict") < 0:
    raise RuntimeError("Failed to load libedm4hepDict")

if EDM4HEP_HAS_RDF:
    if ROOT.gSystem.Load("libedm4hepRDF") < 0:
        raise RuntimeError("Failed to load libedm4hepRDF")

    if ROOT.gInterpreter.LoadFile("edm4hep/utils/dataframe.h") != 0:
        raise RuntimeError("Failed to load dataframe.h")

if ROOT.gInterpreter.LoadFile("edm4hep/utils/kinematics.h") != 0:
    raise RuntimeError("Failed to load kinematics.h")

if ROOT.gInterpreter.LoadFile("edm4hep/Constants.h") != 0:
    raise RuntimeError("Failed to load Constants.h")

if ROOT.gInterpreter.LoadFile("edm4hep/utils/vector_utils.h") != 0:
    raise RuntimeError("Failed to load vector_utils.h")

from ROOT import edm4hep  # noqa: E402

import cppyy  # noqa: E402
from podio.pythonizations import load_pythonizations  # noqa: E402

load_pythonizations("edm4hep")


def _pythonize_cov_matrix(class_, name):
    """Make the CovMatrixNf components behave like python sequences

    operator[] is not bounds checked, so without this iterating over a
    covariance matrix reads past the end of the underlying storage
    """
    if not name.startswith("CovMatrix"):
        return

    getitem = class_.__getitem__
    setitem = class_.__setitem__

    def check_index(self, i):
        size = len(self.values)
        if not -size <= i < size:
            raise IndexError(f"{name} index out of range")
        return i % size

    class_.__len__ = lambda self: len(self.values)
    class_.__iter__ = lambda self: iter(self.values)
    class_.__getitem__ = lambda self, i: getitem(self, check_index(self, i))
    class_.__setitem__ = lambda self, i, v: setitem(self, check_index(self, i), v)


cppyy.py.add_pythonization(_pythonize_cov_matrix, "edm4hep")

# Make TAB completion work for utils
setattr(edm4hep, "utils", edm4hep.utils)

# set package attributes for edm4hep
edm4hep.__version__ = __version__
edm4hep.__name__ = __name__
edm4hep.__spec__ = __spec__
edm4hep.__path__ = __path__
edm4hep.__file__ = __file__

# Make `import edm4hep` work
sys.modules["edm4hep"] = edm4hep
