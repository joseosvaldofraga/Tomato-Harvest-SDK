# examples/rest_wrapper/app.py

from fastapi import FastAPI, UploadFile, File, HTTPException
from fastapi.responses import JSONResponse
import uvicorn
import cv2
import numpy as np
import os

# Import our compiled C++ pybind11 module
try:
    import harvest_sdk_python
except ImportError:
    raise RuntimeError("harvest_sdk_python module not found. Did you run `pip install .` in the bindings/python folder?")

app = FastAPI(
    title="Tomato Harvest API",
    description="REST API Wrapper for Tomato Harvest SDK built with FastAPI and pybind11 (C++)",
    version="0.1.0"
)

# Inicializa o SDK usando o perfil de Tomate Cereja
try:
    sdk = harvest_sdk_python.HarvestSDK(
        confidence_threshold=0.5,
        max_image_width=1280,
        use_gpu=0,
        calibration_file="/media/fragatec/SSD/projetos/estudos/TomatoHarvestSDK/calibration/profiles/cherry_tomato.json"
    )
except Exception as e:
    print(f"Failed to initialize SDK: {e}")
    sdk = None

# Cache de instâncias do SDK por variedade para não re-alocar memória a cada request
sdk_instances = {}

def get_sdk(variety: str):
    if variety not in sdk_instances:
        # Resolve o caminho do perfil
        profile_path = f"/media/fragatec/SSD/projetos/estudos/TomatoHarvestSDK/calibration/profiles/{variety}.json"
        if not os.path.exists(profile_path):
            profile_path = "" # Fallback para default interno
            
        sdk_instances[variety] = harvest_sdk_python.HarvestSDK(
            confidence_threshold=0.5,
            max_image_width=1280,
            use_gpu=0,
            calibration_file=profile_path
        )
    return sdk_instances[variety]

@app.post("/api/v1/analyze", summary="Analyze an image of tomatoes")
async def analyze_image(variety: str = "carmem", crate_type: str = "none", file: UploadFile = File(...)):
    """
    Receives an image and a variety name.
    crate_type: none, standard_56x36 (Caixa Hortifrúti 56x36x31)
    """
    current_sdk = get_sdk(variety)
    
    # Mapeamento de caixas e recipientes padrão
    crate_width = 0.0
    crate_vol = 0.0
    if crate_type == "standard_56x36":
        crate_width = 56.0
        crate_vol = 49.0 # Caixa Hortifrúti Comum
    elif crate_type == "standard_bin_530L":
        crate_width = 121.0 # Largura padrão do Bin plástico
        crate_vol = 530.0   # Volume útil em litros (aprox. 450-500kg de tomate)
    
    try:
        contents = await file.read()
        nparr = np.frombuffer(contents, np.uint8)
        img_bgr = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
        
        if img_bgr is None:
            raise HTTPException(status_code=400, detail="Invalid image file")

        img_rgb = cv2.cvtColor(img_bgr, cv2.COLOR_BGR2RGB)
        
        # Agora o analyze aceita parâmetros de caixa
        result = current_sdk.analyze(img_rgb, crate_width, crate_vol)

        if result["error_code"] != 0:
            raise HTTPException(status_code=500, detail=f"SDK Error: {result['error_msg']}")

        # Arredondamentos para o JSON ficar limpo
        for key in result:
            if isinstance(result[key], float):
                result[key] = round(result[key], 3)

        return JSONResponse(content={
            "status": "success",
            "data": result
        })

    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))

if __name__ == "__main__":
    uvicorn.run("app:app", host="0.0.0.0", port=8080, reload=True)
