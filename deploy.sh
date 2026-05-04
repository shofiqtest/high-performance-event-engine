#!/bin/bash
# deploy.sh — Run once to build and deploy the event engine to Azure
# Usage: bash deploy.sh

ACR="eventengineacr"
RG="event-engine-rg"
AKS="event-engine-aks"
IMAGE="event-engine:v1"
LOCATION="eastus"

echo ""
echo "=== Step 1: Login to Azure ==="
az login

echo ""
echo "=== Step 2: Build C++ app and push image to ACR ==="
echo "    (Azure builds it in the cloud — no local Docker needed)"
az acr build \
    --registry $ACR \
    --image $IMAGE \
    --file Dockerfile \
    .

echo ""
echo "=== Step 3: Create AKS cluster (this takes ~5 minutes) ==="
az aks create \
    --resource-group $RG \
    --name $AKS \
    --node-count 1 \
    --node-vm-size Standard_D2s_v3 \
    --attach-acr $ACR \
    --generate-ssh-keys \
    --location $LOCATION

echo ""
echo "=== Step 4: Connect kubectl to your AKS cluster ==="
az aks get-credentials \
    --resource-group $RG \
    --name $AKS

echo ""
echo "=== Step 5: Deploy the Kubernetes job ==="
kubectl apply -f kubernetes/job.yaml

echo ""
echo "=== Step 6: Watch the job run ==="
echo "    Waiting for pod to start..."
sleep 10
kubectl get jobs
kubectl get pods -l app=event-engine

echo ""
echo "To see benchmark output, run:"
echo "    kubectl logs -l app=event-engine"
echo ""
echo "Done!"
