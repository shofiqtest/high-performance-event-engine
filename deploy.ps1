# deploy.ps1 — Run this once to build and deploy the event engine to Azure
# Usage: .\deploy.ps1

$ACR       = "eventengineacr"
$RG        = "event-engine-rg"
$AKS       = "event-engine-aks"
$IMAGE     = "event-engine:v1"
$LOCATION  = "eastus"

Write-Host ""
Write-Host "=== Step 1: Login to Azure ===" -ForegroundColor Cyan
az login

Write-Host ""
Write-Host "=== Step 2: Build C++ app and push image to ACR ===" -ForegroundColor Cyan
Write-Host "    (Azure builds it in the cloud — no local Docker needed)"
az acr build `
    --registry $ACR `
    --image $IMAGE `
    --file Dockerfile `
    .

Write-Host ""
Write-Host "=== Step 3: Create AKS cluster (this takes ~5 minutes) ===" -ForegroundColor Cyan
az aks create `
    --resource-group $RG `
    --name $AKS `
    --node-count 1 `
    --node-vm-size Standard_D2s_v3 `
    --attach-acr $ACR `
    --generate-ssh-keys `
    --location $LOCATION

Write-Host ""
Write-Host "=== Step 4: Connect kubectl to your AKS cluster ===" -ForegroundColor Cyan
az aks get-credentials `
    --resource-group $RG `
    --name $AKS

Write-Host ""
Write-Host "=== Step 5: Deploy the Kubernetes job ===" -ForegroundColor Cyan
kubectl apply -f kubernetes/job.yaml

Write-Host ""
Write-Host "=== Step 6: Watch the job run ===" -ForegroundColor Cyan
Write-Host "    Waiting for pod to start..."
Start-Sleep -Seconds 10
kubectl get jobs
kubectl get pods -l app=event-engine

Write-Host ""
Write-Host "To see the benchmark output, run:" -ForegroundColor Yellow
Write-Host '    kubectl logs -l app=event-engine'
Write-Host ""
Write-Host "Done!" -ForegroundColor Green
