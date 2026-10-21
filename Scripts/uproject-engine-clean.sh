#!/bin/sh
# Git "clean" filter for *.uproject: always commit EngineAssociation as "5.8".
# The working copy may hold an engine GUID (UE rewrites it for source builds);
# that is left alone locally and only normalized on the way into git.
sed -E 's/("EngineAssociation"[[:space:]]*:[[:space:]]*)"[^"]*"/\1"5.8"/'
