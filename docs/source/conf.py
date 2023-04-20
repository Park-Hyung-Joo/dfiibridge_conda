# Configuration file for the Sphinx documentation builder.
#
# This file only contains a selection of the most common options. For a full
# list see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

# -- Path setup --------------------------------------------------------------

# If extensions (or modules to document with autodoc) are in another directory,
# add these directories to sys.path here. If the directory is relative to the
# documentation root, use os.path.abspath to make it absolute, like shown here.
#
import os
import sys
import datetime
from pathlib import Path

import dfiibridge_server

sys.path.append("../../")
sys.path.append("../")

#sysadd = os.path.abspath("../../lib/python")
#if not os.path.isdir(sysadd):
#    raise Exception(f"{sysadd} does not exist!")

#sys.path.insert(0, sysadd)

# -- Project information -----------------------------------------------------


# extract project name and current year
project = f"DfiiBridge {dfiibridge_server.__version__}"
copyright = f"{datetime.date.today().year}, {dfiibridge_server.__author__}"
author = dfiibridge_server.__author__

# The full version, including alpha/beta/rc tags
release = dfiibridge_server.__version__

# -- General configuration ---------------------------------------------------

# Add any Sphinx extension module names here, as strings. They can be
# extensions coming with Sphinx (named 'sphinx.ext.*') or your custom
# ones.
extensions = ['sphinx.ext.autodoc', 'sphinx.ext.autosummary', 'nbsphinx',
              'sphinxcontrib.napoleon', 'sphinx.ext.viewcode',
              'myst_parser', 'breathe' ]

source_suffix = {
    '.rst': 'restructuredtext',
    '.txt': 'markdown',
    '.md': 'markdown',
}

autodoc_default_options = {
    'members': True,
    'special-members': False,
    'private-members': False,
    'inherited-members': False,
    'undoc-members': True,
    'exclude-members': '__weakref__,__dict__,__module',
}

# Add any paths that contain templates here, relative to this directory.
templates_path = ['_templates']

# List of patterns, relative to source directory, that match files and
# directories to ignore when looking for source files.
# This pattern also affects html_static_path and html_extra_path.
exclude_patterns = []

autosummary_generate = True
autosummary_imported_members = True

# ignore certain modules that are not readily available during doc generation
#autodoc_mock_imports = ["ifxDfiiBridge"]


# -- Options for HTML output -------------------------------------------------

# The theme to use for HTML and HTML Help pages.  See the documentation for
# a list of builtin themes.
#
html_theme = 'sphinx_rtd_theme'

# Add any paths that contain custom static files (such as style sheets) here,
# relative to this directory. They are copied after the builtin static files,
# so a file named "default.css" will overwrite the builtin "default.css".
html_static_path = []

html_copy_source = False

html_show_sphinx = False

# Automatically extract typehints when specified and place them in
# descriptions of the relevant function/method.
autodoc_typehints = "description"

# Don't show class signature with the class' name.
autodoc_class_signature = "separated"

html_theme_options = {
}

# set the directory with the doxygen xml output
doxygen_output_dir = Path(os.environ.get("DOXYGEN_OUTPUT_DIR", "../output_doxygen"))
breathe_projects = {"DfiiBridge": os.path.join(doxygen_output_dir.absolute(), "xml")}
breathe_default_project = "DfiiBridge"
