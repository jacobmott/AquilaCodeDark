@echo off
setlocal
for %%I in ("%~dp0..\.runtime\boarding-review-r273") do set "review=%%~fI"
if not exist "%review%\package\Windows\Aquila.exe" (
    echo Build the local boarding test with scripts\ship-art-review\boarding_review_run.py build.
    exit /b 1
)
start "" "%review%\package\Windows\Aquila.exe" -AquilaMode=Boarding -AquilaBoardingShip=DeltaTree -AquilaReviewedBoarding "-AquilaSaveDir=%review%\play\Campaign" "-UserDir=%review%\play\User" -windowed -NoSplash
