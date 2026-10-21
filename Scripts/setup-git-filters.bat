@echo off
rem One-time setup per clone: normalize EngineAssociation to "5.8" when committing.
cd /d "%~dp0.."
git config filter.uprojectengine.clean "sh Scripts/uproject-engine-clean.sh"
git config filter.uprojectengine.required false
echo Git filter "uprojectengine" configured.
