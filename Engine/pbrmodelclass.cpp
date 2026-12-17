////////////////////////////////////////////////////////////////////////////////
// Filename: pbrmodelclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "pbrmodelclass.h"
#include <cmath>


PBRModelClass::PBRModelClass()
{
	m_vertexBuffer = 0;
	m_indexBuffer = 0;
	m_instanceBuffer = 0;
	m_vertexCount = 0;
	m_indexCount = 0;
	m_instanceCount = 0;
	m_boundingRadius = 0.0f;
	m_model = 0;
	m_AlbedoTexture = 0;
	m_NormalMapTexture = 0;
	m_MetallicTexture = 0;
	m_RoughnessTexture = 0;
	m_AOTexture = 0;
}


PBRModelClass::PBRModelClass(const PBRModelClass& other)
{
}


PBRModelClass::~PBRModelClass()
{
}


bool PBRModelClass::Initialize(ID3D11Device* device, char* modelFilename, WCHAR* albedoFilename, WCHAR* normalFilename,
	WCHAR* metallicFilename, WCHAR* roughnessFilename, WCHAR* aoFilename)
{
	bool result;

	string filename = modelFilename;
	transform(filename.begin(), filename.end(), filename.begin(), ::tolower);
	//OBJ path
	if (filename.find(".obj") != string::npos)
	{
		result = LoadObjModel(device, modelFilename, albedoFilename, normalFilename, metallicFilename, roughnessFilename, aoFilename);
		if (!result)
		{
			return false;
		}

		return true;
	}
	
	result = LoadModel(modelFilename);
	if (!result)
	{
		return false;
	}

	CalculateModelVectors();
	
	result = InitializeBuffers(device);
	if (!result)
	{
		return false;
	}

	result = LoadTextures(device, albedoFilename, normalFilename, metallicFilename, roughnessFilename, aoFilename);
	if (!result)
	{
		return false;
	}

	return true;
}

bool PBRModelClass::InitializeInstanced(ID3D11Device* device, char* modelFilename, WCHAR* albedoFilename, WCHAR* normalFilename, WCHAR* metallicFilename, WCHAR* roughnessFilename, WCHAR* aoFilename, int instanceCount, XMFLOAT3 instanceAreaCenter, XMFLOAT2 instanceAreaSize)
{
	bool result;

	std::string filename = modelFilename;
	std::transform(filename.begin(), filename.end(), filename.begin(), ::tolower);

	// OBJ path.
	if (filename.find(".obj") != std::string::npos)
	{
		result = LoadObjModel(
			device,
			modelFilename,
			albedoFilename,
			normalFilename,
			metallicFilename,
			roughnessFilename,
			aoFilename
		);

		if (!result)
		{
			return false;
		}
	}
	else
	{
		result = LoadModel(modelFilename);
		if (!result)
		{
			return false;
		}

		CalculateModelVectors();

		result = InitializeBuffers(device);
		if (!result)
		{
			return false;
		}

		result = LoadTextures(
			device,
			albedoFilename,
			normalFilename,
			metallicFilename,
			roughnessFilename,
			aoFilename
		);

		if (!result)
		{
			return false;
		}
	}

	result = InitializeInstanceBuffer(
		device,
		instanceCount,
		instanceAreaCenter,
		instanceAreaSize
	);

	if (!result)
	{
		return false;
	}

	return true;
}


void PBRModelClass::Shutdown()
{
	// Release the model textures.
	ReleaseTextures();

	// Shutdown the vertex and index buffers.
	ShutdownBuffers();

	// Release the model data.
	ReleaseModel();

	return;
}


void PBRModelClass::Render(ID3D11DeviceContext* deviceContext)
{
	// Put the vertex and index buffers on the graphics pipeline to prepare them for drawing.
	RenderBuffers(deviceContext);

	return;
}


int PBRModelClass::GetInstanceCount()
{
	return m_instanceCount;
}

int PBRModelClass::GetIndexCount()
{
	return m_indexCount;
}

float PBRModelClass::GetBoundingRadius()
{
	return m_boundingRadius;
}


ID3D11ShaderResourceView* PBRModelClass::GetAlbedoTexture()
{
	return m_AlbedoTexture->GetTexture();
}


ID3D11ShaderResourceView* PBRModelClass::GetNormalMapTexture()
{
	return m_NormalMapTexture->GetTexture();
}


ID3D11ShaderResourceView* PBRModelClass::GetMetallicTexture()
{
	return m_MetallicTexture->GetTexture();
}


ID3D11ShaderResourceView* PBRModelClass::GetRoughnessTexture()
{
	return m_RoughnessTexture->GetTexture();
}


ID3D11ShaderResourceView* PBRModelClass::GetAOTexture()
{
	return m_AOTexture->GetTexture();
}


bool PBRModelClass::InitializeBuffers(ID3D11Device* device)
{
	VertexType* vertices;
	unsigned long* indices;
	D3D11_BUFFER_DESC vertexBufferDesc, indexBufferDesc;
	D3D11_SUBRESOURCE_DATA vertexData, indexData;
	HRESULT result;
	int i;


	// Create the vertex array.
	vertices = new VertexType[m_vertexCount];
	if(!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[m_indexCount];
	if(!indices)
	{
		return false;
	}

	// Load the vertex array and index array with data.
	for(i=0; i<m_vertexCount; i++)
	{
		vertices[i].position = XMFLOAT3(m_model[i].x, m_model[i].y, m_model[i].z);
		vertices[i].texture = XMFLOAT2(m_model[i].tu, m_model[i].tv);
		vertices[i].normal = XMFLOAT3(m_model[i].nx, m_model[i].ny, m_model[i].nz);
		vertices[i].tangent = XMFLOAT3(m_model[i].tx, m_model[i].ty, m_model[i].tz);
		vertices[i].binormal = XMFLOAT3(m_model[i].bx, m_model[i].by, m_model[i].bz);

		indices[i] = i;
	}

	// Set up the description of the static vertex buffer.
	vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	vertexBufferDesc.ByteWidth = sizeof(VertexType) * m_vertexCount;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertexBufferDesc.CPUAccessFlags = 0;
	vertexBufferDesc.MiscFlags = 0;
	vertexBufferDesc.StructureByteStride = 0;

	// Give the subresource structure a pointer to the vertex data.
	vertexData.pSysMem = vertices;
	vertexData.SysMemPitch = 0;
	vertexData.SysMemSlicePitch = 0;

	// Now create the vertex buffer.
	result = device->CreateBuffer(&vertexBufferDesc, &vertexData, &m_vertexBuffer);
	if(FAILED(result))
	{
		return false;
	}

	// Set up the description of the static index buffer.
	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * m_indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	indexBufferDesc.CPUAccessFlags = 0;
	indexBufferDesc.MiscFlags = 0;
	indexBufferDesc.StructureByteStride = 0;

	// Give the subresource structure a pointer to the index data.
	indexData.pSysMem = indices;
	indexData.SysMemPitch = 0;
	indexData.SysMemSlicePitch = 0;

	// Create the index buffer.
	result = device->CreateBuffer(&indexBufferDesc, &indexData, &m_indexBuffer);
	if(FAILED(result))
	{
		return false;
	}

	// Release the arrays now that the vertex and index buffers have been created and loaded.
	delete [] vertices;
	vertices = 0;

	delete [] indices;
	indices = 0;

	return true;
}


void PBRModelClass::ShutdownBuffers()
{
	ShutdownInstanceBuffer();
	// Release the index buffer.
	if(m_indexBuffer)
	{
		m_indexBuffer->Release();
		m_indexBuffer = 0;
	}

	// Release the vertex buffer.
	if(m_vertexBuffer)
	{
		m_vertexBuffer->Release();
		m_vertexBuffer = 0;
	}

	return;
}

bool PBRModelClass::InitializeInstanceBuffer(ID3D11Device* device, int instanceCount, XMFLOAT3 instanceAreaCenter, XMFLOAT2 instanceAreaSize)
{
	InstanceType* instances;
	D3D11_BUFFER_DESC instanceBufferDesc;
	D3D11_SUBRESOURCE_DATA instanceData;
	HRESULT result;

	m_instanceCount = instanceCount;

	instances = new InstanceType[m_instanceCount];
	if (!instances)
	{
		return false;
	}

	for (int i = 0; i < m_instanceCount; i++)
	{
		float randomX = ((float)rand() / RAND_MAX) - 0.5f;
		float randomZ = ((float)rand() / RAND_MAX) - 0.5f;

		float x = instanceAreaCenter.x + (randomX * instanceAreaSize.x);
		float y = instanceAreaCenter.y;
		float z = instanceAreaCenter.z + (randomZ * instanceAreaSize.y);

		instances[i].position = XMFLOAT3(x, y, z);
		instances[i].padding = 0.0f;
	}

	instanceBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	instanceBufferDesc.ByteWidth = sizeof(InstanceType) * m_instanceCount;
	instanceBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	instanceBufferDesc.CPUAccessFlags = 0;
	instanceBufferDesc.MiscFlags = 0;
	instanceBufferDesc.StructureByteStride = 0;

	instanceData.pSysMem = instances;
	instanceData.SysMemPitch = 0;
	instanceData.SysMemSlicePitch = 0;

	result = device->CreateBuffer(&instanceBufferDesc, &instanceData, &m_instanceBuffer);
	if (FAILED(result))
	{
		delete[] instances;
		instances = 0;
		return false;
	}

	delete[] instances;
	instances = 0;

	return true;
}

void PBRModelClass::ShutdownInstanceBuffer()
{
	if (m_instanceBuffer)
	{
		m_instanceBuffer->Release();
		m_instanceBuffer = 0;
	}

	m_instanceCount = 0;

	return;
}


void PBRModelClass::RenderBuffers(ID3D11DeviceContext* deviceContext)
{
	unsigned int strides[2];
	unsigned int offsets[2];
	ID3D11Buffer* bufferPointers[2];

	if (m_instanceBuffer)
	{
		strides[0] = sizeof(VertexType);
		strides[1] = sizeof(InstanceType);

		offsets[0] = 0;
		offsets[1] = 0;

		bufferPointers[0] = m_vertexBuffer;
		bufferPointers[1] = m_instanceBuffer;

		deviceContext->IASetVertexBuffers(0, 2, bufferPointers, strides, offsets);
	}
	else
	{
		unsigned int stride = sizeof(VertexType);
		unsigned int offset = 0;

		deviceContext->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);
	}

	deviceContext->IASetIndexBuffer(m_indexBuffer, DXGI_FORMAT_R32_UINT, 0);
	deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	return;
}


bool PBRModelClass::LoadTextures(ID3D11Device* device, WCHAR* albedoFilename, WCHAR* normalFilename,
	WCHAR* metallicFilename, WCHAR* roughnessFilename, WCHAR* aoFilename)
{
	bool result;


	// Create and initialize the albedo texture object.
	m_AlbedoTexture = new TextureClass;
	if(!m_AlbedoTexture)
	{
		return false;
	}

	result = m_AlbedoTexture->Initialize(device, albedoFilename);
	if(!result)
	{
		return false;
	}

	// Create and initialize the normal map texture object.
	m_NormalMapTexture = new TextureClass;
	if(!m_NormalMapTexture)
	{
		return false;
	}

	result = m_NormalMapTexture->Initialize(device, normalFilename);
	if(!result)
	{
		return false;
	}

	// Create and initialize the metallic texture object.
	m_MetallicTexture = new TextureClass;
	if(!m_MetallicTexture)
	{
		return false;
	}

	result = m_MetallicTexture->Initialize(device, metallicFilename);
	if(!result)
	{
		return false;
	}

	// Create and initialize the roughness texture object.
	m_RoughnessTexture = new TextureClass;
	if(!m_RoughnessTexture)
	{
		return false;
	}

	result = m_RoughnessTexture->Initialize(device, roughnessFilename);
	if(!result)
	{
		return false;
	}

	// Create and initialize the ambient occlusion texture object.
	m_AOTexture = new TextureClass;
	if(!m_AOTexture)
	{
		return false;
	}

	result = m_AOTexture->Initialize(device, aoFilename);
	if(!result)
	{
		return false;
	}

	return true;
}


void PBRModelClass::ReleaseTextures()
{
	// Release the texture objects.
	if(m_AlbedoTexture)
	{
		m_AlbedoTexture->Shutdown();
		delete m_AlbedoTexture;
		m_AlbedoTexture = 0;
	}

	if(m_NormalMapTexture)
	{
		m_NormalMapTexture->Shutdown();
		delete m_NormalMapTexture;
		m_NormalMapTexture = 0;
	}

	if(m_MetallicTexture)
	{
		m_MetallicTexture->Shutdown();
		delete m_MetallicTexture;
		m_MetallicTexture = 0;
	}

	if(m_RoughnessTexture)
	{
		m_RoughnessTexture->Shutdown();
		delete m_RoughnessTexture;
		m_RoughnessTexture = 0;
	}

	if(m_AOTexture)
	{
		m_AOTexture->Shutdown();
		delete m_AOTexture;
		m_AOTexture = 0;
	}

	return;
}


bool PBRModelClass::LoadModel(char* filename)
{
	ifstream fin;
	char input;
	int i;


	// Open the model file.  If it could not open the file then exit.
	fin.open(filename);
	if(fin.fail())
	{
		return false;
	}

	// Read up to the value of vertex count.
	fin.get(input);
	while(input != ':')
	{
		fin.get(input);
	}

	// Read in the vertex count.
	fin >> m_vertexCount;

	// Set the number of indices to be the same as the vertex count.
	m_indexCount = m_vertexCount;

	// Create the model using the vertex count that was read in.
	m_model = new ModelType[m_vertexCount];
	if(!m_model)
	{
		return false;
	}

	// Read up to the beginning of the data.
	fin.get(input);
	while(input != ':')
	{
		fin.get(input);
	}
	fin.get(input);
	fin.get(input);

	// Read in the vertex data.
	for(i=0; i<m_vertexCount; i++)
	{
		fin >> m_model[i].x >> m_model[i].y >> m_model[i].z;
		fin >> m_model[i].tu >> m_model[i].tv;
		fin >> m_model[i].nx >> m_model[i].ny >> m_model[i].nz;
		float radiusSquared = m_model[i].x * m_model[i].x + m_model[i].y * m_model[i].y + m_model[i].z * m_model[i].z;
		m_boundingRadius = max(m_boundingRadius, sqrtf(radiusSquared));
	}

	// Close the model file.
	fin.close();

	return true;
}


void PBRModelClass::ReleaseModel()
{
	if(m_model)
	{
		delete [] m_model;
		m_model = 0;
	}

	return;
}

bool PBRModelClass::LoadObjModel(ID3D11Device* device, char* filename, WCHAR* albedoFilename, WCHAR* normalFilename, WCHAR* metallicFilename, WCHAR* roughnessFilename, WCHAR* aoFilename)
{
	tinyobj::ObjReaderConfig reader_config;
	reader_config.triangulate = true;

	tinyobj::ObjReader reader;
	if (!reader.ParseFromFile(filename, reader_config))
	{
		return false;
	}

	const auto& attrib = reader.GetAttrib();
	const auto& shapes = reader.GetShapes();

	std::vector<VertexType> vertices;
	std::vector<unsigned long> indices;
	std::unordered_map<std::string, unsigned long> vertexCache;

	for (const auto& shape : shapes)
	{
		size_t index_offset = 0;

		for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++)
		{
			size_t fv = shape.mesh.num_face_vertices[f];

			for (size_t v = 0; v < fv; v++)
			{
				tinyobj::index_t idx = shape.mesh.indices[index_offset + v];

				VertexType vertex;

				int v_idx = idx.vertex_index;
				vertex.position = XMFLOAT3(
					attrib.vertices[3 * v_idx + 0],
					attrib.vertices[3 * v_idx + 1],
					attrib.vertices[3 * v_idx + 2]
				);
				float radiusSquared = vertex.position.x * vertex.position.x + vertex.position.y * vertex.position.y + vertex.position.z * vertex.position.z;
				m_boundingRadius = max(m_boundingRadius, sqrtf(radiusSquared));

				if (idx.texcoord_index >= 0)
				{
					int t_idx = idx.texcoord_index;
					vertex.texture = XMFLOAT2(
						attrib.texcoords[2 * t_idx + 0],
						1.0f - attrib.texcoords[2 * t_idx + 1]
					);
				}
				else
				{
					vertex.texture = XMFLOAT2(0.0f, 0.0f);
				}

				if (idx.normal_index >= 0)
				{
					int n_idx = idx.normal_index;
					vertex.normal = XMFLOAT3(
						attrib.normals[3 * n_idx + 0],
						attrib.normals[3 * n_idx + 1],
						attrib.normals[3 * n_idx + 2]
					);
				}
				else
				{
					vertex.normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
				}

				// Temporary tangent/binormal so PBR normal mapping does not crash/use garbage.
				vertex.tangent = XMFLOAT3(1.0f, 0.0f, 0.0f);
				vertex.binormal = XMFLOAT3(0.0f, 0.0f, 1.0f);

				std::string key =
					std::to_string(idx.vertex_index) + "/" +
					std::to_string(idx.texcoord_index) + "/" +
					std::to_string(idx.normal_index);

				if (vertexCache.count(key) == 0)
				{
					vertexCache[key] = (unsigned long)vertices.size();
					vertices.push_back(vertex);
				}

				indices.push_back(vertexCache[key]);
			}

			index_offset += fv;
		}
	}

	m_vertexCount = (int)vertices.size();
	m_indexCount = (int)indices.size();

	if (m_vertexCount == 0 || m_indexCount == 0)
	{
		return false;
	}

	D3D11_BUFFER_DESC vertexBufferDesc;
	ZeroMemory(&vertexBufferDesc, sizeof(vertexBufferDesc));

	vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	vertexBufferDesc.ByteWidth = sizeof(VertexType) * m_vertexCount;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertexBufferDesc.CPUAccessFlags = 0;
	vertexBufferDesc.MiscFlags = 0;
	vertexBufferDesc.StructureByteStride = 0;

	D3D11_SUBRESOURCE_DATA vertexData;
	ZeroMemory(&vertexData, sizeof(vertexData));
	vertexData.pSysMem = vertices.data();

	HRESULT result = device->CreateBuffer(&vertexBufferDesc, &vertexData, &m_vertexBuffer);
	if (FAILED(result))
	{
		return false;
	}

	D3D11_BUFFER_DESC indexBufferDesc;
	ZeroMemory(&indexBufferDesc, sizeof(indexBufferDesc));

	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * m_indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	indexBufferDesc.CPUAccessFlags = 0;
	indexBufferDesc.MiscFlags = 0;
	indexBufferDesc.StructureByteStride = 0;

	D3D11_SUBRESOURCE_DATA indexData;
	ZeroMemory(&indexData, sizeof(indexData));
	indexData.pSysMem = indices.data();

	result = device->CreateBuffer(&indexBufferDesc, &indexData, &m_indexBuffer);
	if (FAILED(result))
	{
		return false;
	}

	result = LoadTextures(
		device,
		albedoFilename,
		normalFilename,
		metallicFilename,
		roughnessFilename,
		aoFilename
	);

	if (!result)
	{
		return false;
	}

	return true;
}


void PBRModelClass::CalculateModelVectors()
{
	int faceCount, i, index;
	TempVertexType vertex1, vertex2, vertex3;
	VectorType tangent, binormal;


	// Calculate the number of faces in the model.
	faceCount = m_vertexCount / 3;

	// Initialize the index to the model data.
	index = 0;

	// Go through all the faces and calculate the the tangent, binormal, and normal vectors.
	for(i=0; i<faceCount; i++)
	{
		// Get the three vertices for this face from the model.
		vertex1.x = m_model[index].x;
		vertex1.y = m_model[index].y;
		vertex1.z = m_model[index].z;
		vertex1.tu = m_model[index].tu;
		vertex1.tv = m_model[index].tv;
		vertex1.nx = m_model[index].nx;
		vertex1.ny = m_model[index].ny;
		vertex1.nz = m_model[index].nz;
		index++;

		vertex2.x = m_model[index].x;
		vertex2.y = m_model[index].y;
		vertex2.z = m_model[index].z;
		vertex2.tu = m_model[index].tu;
		vertex2.tv = m_model[index].tv;
		vertex2.nx = m_model[index].nx;
		vertex2.ny = m_model[index].ny;
		vertex2.nz = m_model[index].nz;
		index++;

		vertex3.x = m_model[index].x;
		vertex3.y = m_model[index].y;
		vertex3.z = m_model[index].z;
		vertex3.tu = m_model[index].tu;
		vertex3.tv = m_model[index].tv;
		vertex3.nx = m_model[index].nx;
		vertex3.ny = m_model[index].ny;
		vertex3.nz = m_model[index].nz;
		index++;

		// Calculate the tangent and binormal of that face.
		CalculateTangentBinormal(vertex1, vertex2, vertex3, tangent, binormal);

		// Store the tangent and binormal for this face back in the model structure.
		m_model[index-1].tx = tangent.x;
		m_model[index-1].ty = tangent.y;
		m_model[index-1].tz = tangent.z;
		m_model[index-1].bx = binormal.x;
		m_model[index-1].by = binormal.y;
		m_model[index-1].bz = binormal.z;

		m_model[index-2].tx = tangent.x;
		m_model[index-2].ty = tangent.y;
		m_model[index-2].tz = tangent.z;
		m_model[index-2].bx = binormal.x;
		m_model[index-2].by = binormal.y;
		m_model[index-2].bz = binormal.z;

		m_model[index-3].tx = tangent.x;
		m_model[index-3].ty = tangent.y;
		m_model[index-3].tz = tangent.z;
		m_model[index-3].bx = binormal.x;
		m_model[index-3].by = binormal.y;
		m_model[index-3].bz = binormal.z;
	}

	return;
}


void PBRModelClass::CalculateTangentBinormal(TempVertexType vertex1, TempVertexType vertex2, TempVertexType vertex3,
	VectorType& tangent, VectorType& binormal)
{
	float vector1[3], vector2[3];
	float tuVector[2], tvVector[2];
	float den;
	float length;


	// Calculate the two vectors for this face.
	vector1[0] = vertex2.x - vertex1.x;
	vector1[1] = vertex2.y - vertex1.y;
	vector1[2] = vertex2.z - vertex1.z;

	vector2[0] = vertex3.x - vertex1.x;
	vector2[1] = vertex3.y - vertex1.y;
	vector2[2] = vertex3.z - vertex1.z;

	// Calculate the tu and tv texture space vectors.
	tuVector[0] = vertex2.tu - vertex1.tu;
	tvVector[0] = vertex2.tv - vertex1.tv;

	tuVector[1] = vertex3.tu - vertex1.tu;
	tvVector[1] = vertex3.tv - vertex1.tv;

	// Calculate the denominator of the tangent/binormal equation.
	den = 1.0f / (tuVector[0] * tvVector[1] - tuVector[1] * tvVector[0]);

	// Calculate the cross products and multiply by the coefficient to get the tangent and binormal.
	tangent.x = (tvVector[1] * vector1[0] - tvVector[0] * vector2[0]) * den;
	tangent.y = (tvVector[1] * vector1[1] - tvVector[0] * vector2[1]) * den;
	tangent.z = (tvVector[1] * vector1[2] - tvVector[0] * vector2[2]) * den;

	binormal.x = (tuVector[0] * vector2[0] - tuVector[1] * vector1[0]) * den;
	binormal.y = (tuVector[0] * vector2[1] - tuVector[1] * vector1[1]) * den;
	binormal.z = (tuVector[0] * vector2[2] - tuVector[1] * vector1[2]) * den;

	// Calculate the length of the tangent and normalize it.
	length = sqrt((tangent.x * tangent.x) + (tangent.y * tangent.y) + (tangent.z * tangent.z));

	tangent.x = tangent.x / length;
	tangent.y = tangent.y / length;
	tangent.z = tangent.z / length;

	// Calculate the length of the binormal and normalize it.
	length = sqrt((binormal.x * binormal.x) + (binormal.y * binormal.y) + (binormal.z * binormal.z));

	binormal.x = binormal.x / length;
	binormal.y = binormal.y / length;
	binormal.z = binormal.z / length;

	return;
}
